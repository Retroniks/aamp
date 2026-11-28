// ----------------------------------------------------------------
// File: gpu_sdl_transfer.cpp
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#include <SDL3/SDL.h>
#include <framework/base/base.h>
#include <framework/graphics/gpu/gpu_buffer.h>
#include <framework/graphics/gpu/gpu_texture.h>
#include "gpu_sdl_config.h"
#include "gpu_sdl_transfer.h"
#include "gpu_sdl_buffer.h"
#include "gpu_sdl_texture.h"

// ----------------------------------------------------------------
// Function:	~FGpuTransferManager_SDL
// Description:	N/A
// ----------------------------------------------------------------
FGpuTransferManager_SDL::~FGpuTransferManager_SDL()
{
	F_ASSERT(m_InitialResources.IsEmpty());
	F_ASSERT(m_InitialBatches.IsEmpty());
	F_ASSERT(m_CompletedInitialResources.IsEmpty());
	F_ASSERT(m_pInitialCommandBuffer == nullptr && m_pInitialCopyPass == nullptr);

	for (const LQueuedBufferUpload& Upload : m_QueuedBufferUploads)
	{
		if (Upload.m_bOwnsTransferBuffer)
			SDL_ReleaseGPUTransferBuffer(m_pSDLDevice, Upload.m_pTransferBuffer);
	}

	if (m_pStagingBuffer != nullptr)
		SDL_ReleaseGPUTransferBuffer(m_pSDLDevice, m_pStagingBuffer);

	m_QueuedBufferUploads.Clear();
	m_PendingTextureUploads.Clear();
}

// ----------------------------------------------------------------
// Function:	UploadBufferData
// Description:	Queue a CPU->GPU buffer copy for the next flush
// ----------------------------------------------------------------
void FGpuTransferManager_SDL::UploadBufferData(FGpuBuffer* pDest, const void* pData, size_t Size, size_t Offset, bool bCycleGpuBuffer)
{
	F_ASSERT(pDest != nullptr && pData != nullptr && Size > 0);

	size_t ResolvedOffset = Offset;
	FGpuBuffer_SDL* pBufferSDL = FGpuBuffer_SDL::Get(pDest, ResolvedOffset);

	LQueuedBufferUpload Upload{};
	Upload.m_pDest = pBufferSDL->GetSDLBuffer();
	Upload.m_Offset = uint32(ResolvedOffset);
	Upload.m_Size = uint32(Size);
	Upload.m_bCycle = bCycleGpuBuffer;

	if (Size <= F_SDL_STAGING_BUFFER_MAX_SIZE)
	{
		F_CRITICAL_SECTION_SCOPE(m_Mutex);
		const uint32 AlignedSize = FAlignUp(uint32(Size), 16);
		m_StagingRequired += AlignedSize;
		if (m_StagingUsed + AlignedSize <= m_StagingCapacity)
		{
			// First write after a flush cycles away from the backing that earlier copies read, later writes append to it
			uint8* pMapped = static_cast<uint8*>(SDL_MapGPUTransferBuffer(m_pSDLDevice, m_pStagingBuffer, m_StagingUsed == 0));
			FMemory::Copy(pMapped + m_StagingUsed, pData, Size);
			SDL_UnmapGPUTransferBuffer(m_pSDLDevice, m_pStagingBuffer);

			Upload.m_pTransferBuffer = m_pStagingBuffer;
			Upload.m_SourceOffset = m_StagingUsed;
			m_StagingUsed += AlignedSize;
			m_QueuedBufferUploads.PushBack(Upload);
			return;
		}
	}

	// Stage in a dedicated transfer buffer when the upload is too large or the shared one is full
	SDL_GPUTransferBufferCreateInfo TransferBufferInfo{};
	TransferBufferInfo.size = uint32(Size);
	TransferBufferInfo.usage = SDL_GPU_TRANSFERBUFFERUSAGE_UPLOAD;

	SDL_GPUTransferBuffer* pTransfer = SDL_CreateGPUTransferBuffer(m_pSDLDevice, &TransferBufferInfo);

	void* pMapped = SDL_MapGPUTransferBuffer(m_pSDLDevice, pTransfer, false);
	FMemory::Copy(pMapped, pData, Size);
	SDL_UnmapGPUTransferBuffer(m_pSDLDevice, pTransfer);

	Upload.m_pTransferBuffer = pTransfer;
	Upload.m_bOwnsTransferBuffer = true;

	F_CRITICAL_SECTION_SCOPE(m_Mutex);
	m_QueuedBufferUploads.PushBack(Upload);
}

// ----------------------------------------------------------------
// Function:	UploadTextureData
// Description:	Stage a CPU->GPU texture upload for the specified mip level
// ----------------------------------------------------------------
void FGpuTransferManager_SDL::UploadTextureData(FGpuTexture* pDest, const void* pData, int MipLevel, int Layer)
{
	F_ASSERT(pDest != nullptr && pData != nullptr);

	FGpuTexture_SDL* pTextureSDL = static_cast<FGpuTexture_SDL*>(pDest);
	const int BytesPerPixel = FGpuTexture::GetFormatBytesPerPixel(pDest->GetFormat());

	// Serialize against FlushQueuedUploads which reads the pending-upload state of this texture on the GPU thread
	F_CRITICAL_SECTION_SCOPE(m_Mutex);
	pTextureSDL->StageUpload(pData, BytesPerPixel, MipLevel, Layer, 1);

	RegisterPendingTexture(pTextureSDL);
}

// ----------------------------------------------------------------
// Function:	UploadTextureSubData
// Description:	Stage a CPU->GPU texture sub-region upload for the specified mip level
// ----------------------------------------------------------------
void FGpuTransferManager_SDL::UploadTextureSubData(FGpuTexture* pDest, const void* pData, int SrcRowPitch, int x, int y, int Width, int Height, int MipLevel, int Layer)
{
	F_ASSERT(pDest != nullptr && pData != nullptr);
	F_ASSERT(Width > 0 && Height > 0);

	FGpuTexture_SDL* pTextureSDL = static_cast<FGpuTexture_SDL*>(pDest);
	const int BytesPerPixel = FGpuTexture::GetFormatBytesPerPixel(pDest->GetFormat());

	// Serialize against FlushQueuedUploads which reads the pending-upload state of this texture on the GPU thread
	F_CRITICAL_SECTION_SCOPE(m_Mutex);
	pTextureSDL->StageSubUpload(pData, SrcRowPitch, BytesPerPixel, x, y, Width, Height, MipLevel, Layer);

	RegisterPendingTexture(pTextureSDL);
}

// ----------------------------------------------------------------
// Function:	QueueInitialBuffer
// Description:	N/A
// ----------------------------------------------------------------
void FGpuTransferManager_SDL::QueueInitialBuffer(FGpuBuffer* pBuffer)
{
	FGpuBuffer_SDL* pBufferSDL = FGpuBuffer_SDL::Get(pBuffer);
	FArray<LQueuedBufferUpload> Uploads;
	{
		FCriticalSectionScope<FMutex> Lock(m_Mutex);
		for (int iUpload = 0; iUpload < m_QueuedBufferUploads.GetNum();)
		{
			if (m_QueuedBufferUploads[iUpload].m_pDest != pBufferSDL->GetSDLBuffer())
			{
				iUpload++;
				continue;
			}

			Uploads.PushBack(FMove(m_QueuedBufferUploads[iUpload]));
			m_QueuedBufferUploads.RemoveAtSwap(iUpload);
		}
	}

	F_ASSERT(Uploads.IsNonEmpty());
	SDL_GPUCopyPass* pCopyPass = GetInitialCopyPass();
	for (const LQueuedBufferUpload& Upload : Uploads)
	{
		SDL_GPUTransferBufferLocation Src{ Upload.m_pTransferBuffer, Upload.m_SourceOffset };
		SDL_GPUBufferRegion Dst{ Upload.m_pDest, Upload.m_Offset, Upload.m_Size };
		SDL_UploadToGPUBuffer(pCopyPass, &Src, &Dst, Upload.m_bCycle);
		if (Upload.m_bOwnsTransferBuffer)
			SDL_ReleaseGPUTransferBuffer(m_pSDLDevice, Upload.m_pTransferBuffer);
	}

	m_InitialResources.PushBack(pBufferSDL);
}

// ----------------------------------------------------------------
// Function:	QueueInitialTexture
// Description:	N/A
// ----------------------------------------------------------------
void FGpuTransferManager_SDL::QueueInitialTexture(FGpuTexture* pTexture)
{
	FGpuTexture_SDL* pTextureSDL = static_cast<FGpuTexture_SDL*>(pTexture);
	F_UNUSED bool bRemoved = false;
	{
		FCriticalSectionScope<FMutex> Lock(m_Mutex);
		bRemoved = m_PendingTextureUploads.Remove(pTextureSDL);
	}
	F_ASSERT(bRemoved);

	pTextureSDL->FlushUpload(GetInitialCopyPass());
	m_InitialResources.PushBack(pTextureSDL);
}

// ----------------------------------------------------------------
// Function:	SubmitInitialResources
// Description:	Submit the copy-only initial-resource batch recorded during admission
// ----------------------------------------------------------------
void FGpuTransferManager_SDL::SubmitInitialResources()
{
	if (m_InitialResources.IsEmpty())
		return;

	F_ASSERT(m_pInitialCommandBuffer != nullptr && m_pInitialCopyPass != nullptr);
	SDL_EndGPUCopyPass(m_pInitialCopyPass);
	m_pInitialCopyPass = nullptr;

	LInitialBatch Batch;
	Batch.m_Resources = FMove(m_InitialResources);
	Batch.m_pFence = SDL_SubmitGPUCommandBufferAndAcquireFence(m_pInitialCommandBuffer);
	F_ASSERT(Batch.m_pFence != nullptr);
	m_pInitialCommandBuffer = nullptr;
	m_InitialBatches.Push(FMove(Batch));
}

// ----------------------------------------------------------------
// Function:	PollCompletedInitialResources
// Description:	N/A
// ----------------------------------------------------------------
void FGpuTransferManager_SDL::PollCompletedInitialResources(FArray<FGpuNativeResource*>& rCompleted)
{
	rCompleted.Append(m_CompletedInitialResources);
	m_CompletedInitialResources.Clear();

	while (m_InitialBatches.IsNonEmpty())
	{
		const LInitialBatch& rBatch = m_InitialBatches.GetFirst();
		if (!SDL_QueryGPUFence(m_pSDLDevice, rBatch.m_pFence))
			break;

		LInitialBatch Batch = m_InitialBatches.Pop();
		SDL_ReleaseGPUFence(m_pSDLDevice, Batch.m_pFence);
		rCompleted.Append(Batch.m_Resources);
	}
}

// ----------------------------------------------------------------
// Function:	DrainInitialResources
// Description:	N/A
// ----------------------------------------------------------------
void FGpuTransferManager_SDL::DrainInitialResources()
{
	SubmitInitialResources();
	SDL_WaitForGPUIdle(m_pSDLDevice);

	while (m_InitialBatches.IsNonEmpty())
	{
		LInitialBatch Batch = m_InitialBatches.Pop();
		SDL_ReleaseGPUFence(m_pSDLDevice, Batch.m_pFence);
		m_CompletedInitialResources.Append(Batch.m_Resources);
	}
}

// ----------------------------------------------------------------
// Function:	RegisterPendingTexture
// Description:	Add a texture with staged uploads to the pending flush list
// ----------------------------------------------------------------
void FGpuTransferManager_SDL::RegisterPendingTexture(FGpuTexture_SDL* pTexture)
{
	F_CRITICAL_SECTION_SCOPE(m_Mutex);
	m_PendingTextureUploads.Insert(pTexture);
}

// ----------------------------------------------------------------
// Function:	FlushQueuedUploads
// Description:	Emit all pending buffer and texture copies through SDL copy passes
// ----------------------------------------------------------------
void FGpuTransferManager_SDL::FlushQueuedUploads(SDL_GPUCommandBuffer* pSDLCommandBuffer)
{
	// Hold the mutex across the whole flush so FlushUpload cannot race the staging calls of the producer
	F_CRITICAL_SECTION_SCOPE(m_Mutex);

	if (m_QueuedBufferUploads.IsNonEmpty())
	{
		SDL_GPUCopyPass* pCopyPass = SDL_BeginGPUCopyPass(pSDLCommandBuffer);

		for (const LQueuedBufferUpload& Upload : m_QueuedBufferUploads)
		{
			SDL_GPUTransferBufferLocation Src{ Upload.m_pTransferBuffer, Upload.m_SourceOffset };
			SDL_GPUBufferRegion Dst{ Upload.m_pDest, Upload.m_Offset, Upload.m_Size };
			SDL_UploadToGPUBuffer(pCopyPass, &Src, &Dst, Upload.m_bCycle);
			if (Upload.m_bOwnsTransferBuffer)
				SDL_ReleaseGPUTransferBuffer(m_pSDLDevice, Upload.m_pTransferBuffer);
		}

		SDL_EndGPUCopyPass(pCopyPass);
		m_QueuedBufferUploads.Clear();
	}

	// Grow the shared transfer buffer when the uploads of this frame did not fit, SDL destroys the old one once the copies from it finish
	if (m_StagingRequired > m_StagingCapacity && m_StagingCapacity < F_SDL_STAGING_BUFFER_MAX_SIZE)
	{
		if (m_pStagingBuffer != nullptr)
			SDL_ReleaseGPUTransferBuffer(m_pSDLDevice, m_pStagingBuffer);

		const uint32 Capacity = FMin(FMath::CeilPowerOfTwo(FMax(m_StagingRequired, F_SDL_STAGING_BUFFER_MIN_SIZE)), F_SDL_STAGING_BUFFER_MAX_SIZE);

		SDL_GPUTransferBufferCreateInfo TransferBufferInfo{};
		TransferBufferInfo.size = Capacity;
		TransferBufferInfo.usage = SDL_GPU_TRANSFERBUFFERUSAGE_UPLOAD;

		m_pStagingBuffer = SDL_CreateGPUTransferBuffer(m_pSDLDevice, &TransferBufferInfo);
		m_StagingCapacity = m_pStagingBuffer != nullptr ? Capacity : 0;
	}

	// Next write cycles the shared transfer buffer away from the copies recorded above
	m_StagingUsed = 0;
	m_StagingRequired = 0;

	if (m_PendingTextureUploads.IsNonEmpty())
	{
		SDL_GPUCopyPass* pCopyPass = SDL_BeginGPUCopyPass(pSDLCommandBuffer);
		for (FGpuTexture_SDL* pTextureSDL : m_PendingTextureUploads)
			pTextureSDL->FlushUpload(pCopyPass);
		SDL_EndGPUCopyPass(pCopyPass);
		m_PendingTextureUploads.Clear();
	}
}

// ----------------------------------------------------------------
// Function:	GetInitialCopyPass
// Description:	Lazily begin the copy-only submission used by the admitted resources of this dispatch
// ----------------------------------------------------------------
SDL_GPUCopyPass* FGpuTransferManager_SDL::GetInitialCopyPass()
{
	if (m_pInitialCopyPass == nullptr)
	{
		m_pInitialCommandBuffer = SDL_AcquireGPUCommandBuffer(m_pSDLDevice);
		F_ASSERT(m_pInitialCommandBuffer != nullptr);
		m_pInitialCopyPass = SDL_BeginGPUCopyPass(m_pInitialCommandBuffer);
		F_ASSERT(m_pInitialCopyPass != nullptr);
	}

	return m_pInitialCopyPass;
}
