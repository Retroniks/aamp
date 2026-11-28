// ----------------------------------------------------------------
// File: gpu_sdl_transfer.h
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#pragma once

#include <SDL3/SDL.h>
#include <framework/base/container/array.h>
#include <framework/base/container/queue.h>
#include <framework/base/container/uniquearray.h>
#include <framework/base/concurrency/mutex.h>
#include <framework/graphics/gpu/gpu_transfer.h>

class FGpuBuffer;
class FGpuTexture_SDL;

// ----------------------------------------------------------------
// Class:		FGpuTransferManager_SDL
// Description:	N/A
// ----------------------------------------------------------------
class FGpuTransferManager_SDL : public FGpuTransferManager
{
	struct LInitialBatch
	{
		FArray<FGpuNativeResource*> m_Resources;
		SDL_GPUFence* m_pFence = nullptr;
	};

	struct LQueuedBufferUpload
	{
		SDL_GPUTransferBuffer* m_pTransferBuffer;
		uint32 m_SourceOffset;
		SDL_GPUBuffer* m_pDest;
		uint32 m_Offset;
		uint32 m_Size;
		bool m_bCycle;
		bool m_bOwnsTransferBuffer; // False when staged in the shared transfer buffer
	};

public:
	FGpuTransferManager_SDL(SDL_GPUDevice* pDevice) : m_pSDLDevice(pDevice) { }
	~FGpuTransferManager_SDL();

	// Queue a CPU -> GPU buffer copy for the next flush
	virtual void UploadBufferData(FGpuBuffer* pDest, const void* pData, size_t Size, size_t Offset, bool bCycleGpuBuffer) override final;
	// Stage a CPU -> GPU texture upload for the next flush
	virtual void UploadTextureData(FGpuTexture* pDest, const void* pData, int nMipLevel, int Layer) override final;
	// Stage a CPU -> GPU texture sub-region upload for the next flush
	virtual void UploadTextureSubData(FGpuTexture* pDest, const void* pData, int SrcRowPitch, int x, int y, int Width, int Height, int MipLevel, int Layer) override final;

	// Move the initial upload of a newly created queued buffer into the next initial-transfer batch
	virtual void QueueInitialBuffer(FGpuBuffer* pBuffer) override final;
	// Move the initial upload of a newly created queued texture into the next initial-transfer batch
	virtual void QueueInitialTexture(FGpuTexture* pTexture) override final;
	// Submit all initial resources queued since the previous submission
	virtual void SubmitInitialResources() override final;
	// Append initial resources whose upload has completed
	virtual void PollCompletedInitialResources(FArray<FGpuNativeResource*>& rCompleted) override final;
	// Wait for and release all initial-transfer work during context teardown
	virtual void DrainInitialResources() override final;

	// Register a texture that already has pending staged uploads (used by CreateTexture)
	void RegisterPendingTexture(FGpuTexture_SDL* pTexture);
	// Emit all pending buffer and texture copies through SDL copy passes
	void FlushQueuedUploads(SDL_GPUCommandBuffer* pSDLCommandBuffer);

private:
	// Lazily begin the copy-only submission used by the admitted resources of this dispatch
	SDL_GPUCopyPass* GetInitialCopyPass();

private:
	FMutex m_Mutex;
	FQueue<LInitialBatch> m_InitialBatches;
	FArray<FGpuNativeResource*> m_InitialResources;
	FArray<FGpuNativeResource*> m_CompletedInitialResources;
	FArray<LQueuedBufferUpload> m_QueuedBufferUploads;
	FUniqueArray<FGpuTexture_SDL*> m_PendingTextureUploads;
	SDL_GPUDevice* m_pSDLDevice;
	SDL_GPUCommandBuffer* m_pInitialCommandBuffer = nullptr;
	SDL_GPUCopyPass* m_pInitialCopyPass = nullptr;
	SDL_GPUTransferBuffer* m_pStagingBuffer = nullptr;
	uint32 m_StagingCapacity = 0;
	uint32 m_StagingUsed = 0;
	uint32 m_StagingRequired = 0; // Aligned bytes shared staging was asked for since the last flush
};
