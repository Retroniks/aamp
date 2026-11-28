// ----------------------------------------------------------------
// File: gpu_vulkan_transfer.h
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#pragma once

#include <vulkan/vulkan.h>
#include <framework/base/container/array.h>
#include <framework/base/container/queue.h>
#include <framework/base/concurrency/mutex.h>
#include <framework/graphics/gpu/gpu_transfer.h>
#include "gpu_vulkan_memory.h"

class FGpuContext_Vulkan;
class FGpuBuffer_Vulkan;
class FGpuTexture_Vulkan;

// ----------------------------------------------------------------
// Class:		FGpuTransferManager_Vulkan
// Description:	Queues CPU->GPU buffer and texture uploads, flushed at Dispatch
// ----------------------------------------------------------------
class FGpuTransferManager_Vulkan : public FGpuTransferManager
{
	struct LCommandPool
	{
		VkCommandPool m_CommandPool = VK_NULL_HANDLE;
		VkCommandBuffer m_CommandBuffer = VK_NULL_HANDLE;
		bool m_bInFlight = false;
	};

	struct LInitialBufferAcquire
	{
		VkBuffer m_Buffer = VK_NULL_HANDLE;
		VkDeviceSize m_Offset = 0;
		VkDeviceSize m_Size = 0;
	};

	struct LInitialTextureAcquire
	{
		VkImage m_Image = VK_NULL_HANDLE;
		VkImageAspectFlags m_AspectFlags = 0;
	};

	struct LInitialBatch
	{
		FArray<FGpuNativeResource*> m_Resources;
		FArray<FGpuStagingRelease_Vulkan> m_StagingReleases;
		FArray<LInitialBufferAcquire> m_BufferAcquires;
		FArray<LInitialTextureAcquire> m_TextureAcquires;
		uint64 m_TimelineValue = 0;
		int m_iCommandPool = -1;
	};

	struct LQueuedBufferUpload
	{
		VkBuffer m_StagingBuffer;
		FGpuAllocation m_StagingAllocation;
		VkDeviceSize m_StagingCapacity; // 0 when the staging buffer is not pooled
		VkBuffer m_DestinationBuffer;
		VkDeviceSize m_DestinationOffset;
		VkDeviceSize m_Size;
	};

	struct LPooledStaging
	{
		VkBuffer m_Buffer;
		FGpuAllocation m_Allocation;
		VkDeviceSize m_Capacity;
		uint64 m_SubmitId; // Graphics submission that last read the buffer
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
	~FGpuTransferManager_Vulkan();

	// Queue a CPU->GPU buffer copy for the next flush
	virtual void UploadBufferData(FGpuBuffer* pDest, const void* pData, size_t Size, size_t Offset, bool bCycleGpuBuffer) override final;
	// Stage a CPU->GPU texture upload for the next flush
	virtual void UploadTextureData(FGpuTexture* pDest, const void* pData, int MipLevel, int Layer) override final;
	// Stage a CPU->GPU texture sub-region upload for the next flush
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

	// Record graphics-queue acquire barriers for completed initial transfers
	void FlushInitialResourceAcquires(VkCommandBuffer CommandBuffer);
	// Return and clear the transfer timeline value required by the next graphics submission
	uint64 TakeInitialResourceWaitValue();
	// Returns the timeline semaphore signalled by initial-resource transfer batches
	VkSemaphore GetInitialResourceTimelineSemaphore() const { return m_TransferTimelineSemaphore; }

	// Register a texture that already has pending staged uploads
	void RegisterPendingTexture(FGpuTexture_Vulkan* pTexture);
	// Execute all queued uploads into the command buffer submitted as SubmitId and recycle or release staging resources
	void FlushQueuedUploads(VkCommandBuffer CommandBuffer, uint64 SubmitId);

private:
	// Create a host visible staging buffer bound to a dedicated mapped allocation
	bool CreateStagingBuffer(VkDeviceSize Size, VkBuffer& rBuffer, FGpuAllocation& rAllocation);
	// Lazily allocate and begin the transfer command buffer of this dispatch
	void BeginInitialBatch();
	// Destroy staging buffers and free their allocations
	void ReleaseStaging(FArray<FGpuStagingRelease_Vulkan>& rStagingReleases);
	// Reset a completed transfer command pool for reuse
	void RecycleCommandPool(LInitialBatch& rBatch);
	// Destroy the cached transfer command pools during teardown
	void DestroyCommandPools();

private:
	FMutex m_Mutex;
	LInitialBatch m_RecordingBatch;
	FArray<LCommandPool> m_CommandPools;
	FQueue<LInitialBatch> m_InitialBatches;
	FArray<LInitialBufferAcquire> m_PendingBufferAcquires;
	FArray<LInitialTextureAcquire> m_PendingTextureAcquires;
	FArray<FGpuNativeResource*> m_CompletedInitialResources;
	FArray<FGpuTexture_Vulkan*> m_PendingTextureUploads;
	FArray<LQueuedBufferUpload> m_QueuedBufferUploads;
	FArray<LSubRegionUpload> m_QueuedSubRegionUploads;
	FArray<LPooledStaging> m_StagingPool;
	FGpuContext_Vulkan* m_pContext = nullptr;
	VkSemaphore m_TransferTimelineSemaphore = VK_NULL_HANDLE;
	uint64 m_TransferTimelineValue = 0;
	uint64 m_GraphicsWaitValue = 0;
	int m_nCommandPoolHighWater = 0;
	bool m_bCommandPoolWarningLogged = false;
};
