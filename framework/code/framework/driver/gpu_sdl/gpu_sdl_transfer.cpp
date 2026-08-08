// ----------------------------------------------------------------
// File: gpu_sdl_transfer.cpp
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#include <SDL3/SDL.h>
#include <framework/base/base.h>
#include <framework/graphics/gpu/gpu_buffer.h>
#include <framework/graphics/gpu/gpu_texture.h>
#include "gpu_sdl_transfer.h"
#include "gpu_sdl_buffer.h"
#include "gpu_sdl_texture.h"

// ----------------------------------------------------------------
// Function:	~FGpuTransferManager_SDL
// Description:	N/A
// ----------------------------------------------------------------
FGpuTransferManager_SDL::~FGpuTransferManager_SDL()
{
	for (const LQueuedBufferUpload& Upload : m_QueuedBufferUploads)
		SDL_ReleaseGPUTransferBuffer(m_pSDLDevice, Upload.m_pTransferBuffer);

	m_QueuedBufferUploads.Clear();
	m_PendingTextureUploads.Clear();
}

// ----------------------------------------------------------------
// Function:	UploadBufferData
// Description:	Queue a CPU→GPU buffer copy for the next flush
// ----------------------------------------------------------------
void FGpuTransferManager_SDL::UploadBufferData(FGpuBuffer* pDest, const void* pData, size_t Size, size_t Offset, bool bCycleGpuBuffer)
{
	F_ASSERT(pDest != nullptr && pData != nullptr && Size > 0);

	size_t ResolvedOffset = Offset;
	FGpuBuffer_SDL* pBufferSDL = FGpuBuffer_SDL::Get(pDest, ResolvedOffset);

	SDL_GPUTransferBufferCreateInfo TransferBufferInfo{};
	TransferBufferInfo.size = uint32(Size);
	TransferBufferInfo.usage = SDL_GPU_TRANSFERBUFFERUSAGE_UPLOAD;

	SDL_GPUTransferBuffer* pTransfer = SDL_CreateGPUTransferBuffer(m_pSDLDevice, &TransferBufferInfo);

	void* pMapped = SDL_MapGPUTransferBuffer(m_pSDLDevice, pTransfer, false);
	FMemory::Copy(pMapped, pData, Size);
	SDL_UnmapGPUTransferBuffer(m_pSDLDevice, pTransfer);

	F_CRITICAL_SECTION_SCOPE(m_Mutex);
	m_QueuedBufferUploads.PushBack({ pTransfer, pBufferSDL->GetSDLBuffer(), uint32(ResolvedOffset), uint32(Size), bCycleGpuBuffer });
}

// ----------------------------------------------------------------
// Function:	UploadTextureData
// Description:	Stage a CPU→GPU texture upload for the specified mip level
// ----------------------------------------------------------------
void FGpuTransferManager_SDL::UploadTextureData(FGpuTexture* pDest, const void* pData, int MipLevel, int Layer)
{
	F_ASSERT(pDest != nullptr && pData != nullptr);

	FGpuTexture_SDL* pTextureSDL = static_cast<FGpuTexture_SDL*>(pDest);
	const int BytesPerPixel = FGpuTexture::GetFormatBytesPerPixel(pDest->GetFormat());

	// Serialize against FlushQueuedUploads which reads this texture's pending-upload state on the GPU thread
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

	// Serialize against FlushQueuedUploads which reads this texture's pending-upload state on the GPU thread
	F_CRITICAL_SECTION_SCOPE(m_Mutex);
	pTextureSDL->StageSubUpload(pData, SrcRowPitch, BytesPerPixel, x, y, Width, Height, MipLevel, Layer);

	RegisterPendingTexture(pTextureSDL);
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
	// Hold the mutex across the whole flush so FlushUpload cannot race the producer's staging calls
	F_CRITICAL_SECTION_SCOPE(m_Mutex);

	if (m_QueuedBufferUploads.IsNonEmpty())
	{
		SDL_GPUCopyPass* pCopyPass = SDL_BeginGPUCopyPass(pSDLCommandBuffer);

		for (const LQueuedBufferUpload& Upload : m_QueuedBufferUploads)
		{
			SDL_GPUTransferBufferLocation Src{ Upload.m_pTransferBuffer, 0 };
			SDL_GPUBufferRegion Dst{ Upload.m_pDest, Upload.m_Offset, Upload.m_Size };
			SDL_UploadToGPUBuffer(pCopyPass, &Src, &Dst, Upload.m_bCycle);
			SDL_ReleaseGPUTransferBuffer(m_pSDLDevice, Upload.m_pTransferBuffer);
		}

		SDL_EndGPUCopyPass(pCopyPass);
		m_QueuedBufferUploads.Clear();
	}

	if (m_PendingTextureUploads.IsNonEmpty())
	{
		SDL_GPUCopyPass* pCopyPass = SDL_BeginGPUCopyPass(pSDLCommandBuffer);
		for (FGpuTexture_SDL* pTextureSDL : m_PendingTextureUploads)
			pTextureSDL->FlushUpload(pCopyPass);
		SDL_EndGPUCopyPass(pCopyPass);
		m_PendingTextureUploads.Clear();
	}
}
