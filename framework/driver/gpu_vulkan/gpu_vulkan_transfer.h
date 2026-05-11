// ----------------------------------------------------------------
// File: gpu_vulkan_transfer.h
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#pragma once

#include <vulkan/vulkan.h>
#include <framework/base/container/array.h>
#include <framework/base/concurrency/mutex.h>
#include <framework/graphics/gpu/gpu_transfer.h>
#include "gpu_vulkan_memory.h"

class FGpuContext_Vulkan;
class FGpuTexture_Vulkan;

// ----------------------------------------------------------------
// Class:		FGpuTransferManager_Vulkan
// Description:	Queues CPU->GPU buffer and texture uploads, flushed at Dispatch
// ----------------------------------------------------------------
class FGpuTransferManager_Vulkan : public FGpuTransferManager
{
	struct LQueuedBufferUpload
	{
		VkBuffer m_StagingBuffer;
		FGpuAllocation m_StagingAllocation;
		VkBuffer m_DestinationBuffer;
		VkDeviceSize m_DestinationOffset;
		VkDeviceSize m_Size;
	};

	struct LSubRegionUpload
	{
		VkBuffer m_StagingBuffer;
		FGpuAllocation m_StagingAllocation;
		FGpuTexture_Vulkan* m_pTexture;
		int m_OffsetX;
		int m_OffsetY;
		int m_Width;
		int m_Height;
		int m_MipLevel;
		int m_Layer;
	};

public:
	FGpuTransferManager_Vulkan(FGpuContext_Vulkan* pContext);
	virtual ~FGpuTransferManager_Vulkan();

	// Queue a CPU->GPU buffer copy for the next flush
	virtual void UploadBufferData(FGpuBuffer* pDest, const void* pData, size_t Size, size_t Offset, bool bCycleGpuBuffer) override final;
	// Stage a CPU->GPU texture upload for the next flush
	virtual void UploadTextureData(FGpuTexture* pDest, const void* pData, int MipLevel, int Layer) override final;
	// Stage a CPU->GPU texture sub-region upload for the next flush
	virtual void UploadTextureSubData(FGpuTexture* pDest, const void* pData, int SrcRowPitch, int x, int y, int Width, int Height, int MipLevel, int Layer) override final;

	// Register a texture that already has pending staged uploads
	void RegisterPendingTexture(FGpuTexture_Vulkan* pTexture);
	// Execute all queued uploads into the provided command buffer and release staging resources
	void FlushQueuedUploads(VkCommandBuffer CommandBuffer);

private:
	FMutex m_Mutex;
	FArray<LQueuedBufferUpload> m_QueuedBufferUploads;
	FArray<LSubRegionUpload> m_QueuedSubRegionUploads;
	FArray<FGpuTexture_Vulkan*> m_PendingTextureUploads;
	FGpuContext_Vulkan* m_pContext = nullptr;
};
