// ----------------------------------------------------------------
// File: gpu_vulkan_transfer.cpp
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#include <framework/base/memory/memory.h>
#include <framework/base/concurrency/mutex.h>
#include "gpu_vulkan_transfer.h"
#include "gpu_vulkan_context.h"
#include "gpu_vulkan_buffer.h"
#include "gpu_vulkan_texture.h"

// ----------------------------------------------------------------
// Function:	FGpuTransferManager_Vulkan
// Description:	N/A
// ----------------------------------------------------------------
FGpuTransferManager_Vulkan::FGpuTransferManager_Vulkan(FGpuContext_Vulkan* pContext)
	: m_pContext(pContext)
{
	VkSemaphoreTypeCreateInfo TypeInfo{};
	TypeInfo.sType = VK_STRUCTURE_TYPE_SEMAPHORE_TYPE_CREATE_INFO;
	TypeInfo.semaphoreType = VK_SEMAPHORE_TYPE_TIMELINE;

	VkSemaphoreCreateInfo SemaphoreInfo{};
	SemaphoreInfo.sType = VK_STRUCTURE_TYPE_SEMAPHORE_CREATE_INFO;
	SemaphoreInfo.pNext = &TypeInfo;
	if (vkCreateSemaphore(m_pContext->GetDevice(), &SemaphoreInfo, nullptr, &m_TransferTimelineSemaphore) != VK_SUCCESS)
		FLog::FatalError("[VulkanDrv] Failed to create initial-resource transfer timeline semaphore");
}

// ----------------------------------------------------------------
// Function:	~FGpuTransferManager_Vulkan
// Description:	N/A
// ----------------------------------------------------------------
FGpuTransferManager_Vulkan::~FGpuTransferManager_Vulkan()
{
	F_ASSERT(m_RecordingBatch.m_Resources.IsEmpty());
	F_ASSERT(m_InitialBatches.IsEmpty());
	F_ASSERT(m_CompletedInitialResources.IsEmpty());
	F_ASSERT(m_CommandPools.IsEmpty());

	const VkDevice Device = m_pContext->GetDevice();

	for (LQueuedBufferUpload& rUpload : m_QueuedBufferUploads)
	{
		vkDestroyBuffer(Device, rUpload.m_StagingBuffer, nullptr);
		m_pContext->GetMemoryAllocator().Free(rUpload.m_StagingAllocation);
	}

	for (LSubRegionUpload& rUpload : m_QueuedSubRegionUploads)
	{
		vkDestroyBuffer(Device, rUpload.m_StagingBuffer, nullptr);
		m_pContext->GetMemoryAllocator().Free(rUpload.m_StagingAllocation);
	}

	for (LPooledStaging& rStaging : m_StagingPool)
	{
		vkDestroyBuffer(Device, rStaging.m_Buffer, nullptr);
		m_pContext->GetMemoryAllocator().Free(rStaging.m_Allocation);
	}

	m_QueuedBufferUploads.Clear();
	m_QueuedSubRegionUploads.Clear();
	m_StagingPool.Clear();
	m_PendingTextureUploads.Clear();

	if (m_TransferTimelineSemaphore != VK_NULL_HANDLE)
		vkDestroySemaphore(Device, m_TransferTimelineSemaphore, nullptr);
}

// ----------------------------------------------------------------
// Function:	UploadBufferData
// Description:	Copy data into a pooled or new staging buffer and queue a device-local copy
// ----------------------------------------------------------------
void FGpuTransferManager_Vulkan::UploadBufferData(FGpuBuffer* pDest, const void* pData, size_t Size, size_t Offset, bool /*bCycleGpuBuffer*/)
{
	FGpuBuffer_Vulkan* pDestBuffer = FGpuBuffer_Vulkan::Get(pDest);

	LQueuedBufferUpload Upload{};
	Upload.m_DestinationBuffer = pDestBuffer->GetBuffer();
	Upload.m_DestinationOffset = Offset;
	Upload.m_Size = Size;

	const bool bPooled = Size <= F_VULKAN_STAGING_POOL_MAX_SIZE;
	if (bPooled)
	{
		FCriticalSectionScope<FMutex> Lock(m_Mutex);
		if (m_StagingPool.IsNonEmpty())
		{
			// Reuse the smallest staging buffer that fits and that no submission still reads
			const uint64 CompletedId = m_pContext->GetLastCompletedId();
			int iBest = -1;
			for (int iStaging = 0; iStaging < m_StagingPool.GetNum(); iStaging++)
			{
				const LPooledStaging& rStaging = m_StagingPool[iStaging];
				if (rStaging.m_Capacity < Size || rStaging.m_SubmitId > CompletedId)
					continue;
				if (iBest == -1 || rStaging.m_Capacity < m_StagingPool[iBest].m_Capacity)
					iBest = iStaging;
			}

			if (iBest != -1)
			{
				Upload.m_StagingBuffer = m_StagingPool[iBest].m_Buffer;
				Upload.m_StagingAllocation = m_StagingPool[iBest].m_Allocation;
				Upload.m_StagingCapacity = m_StagingPool[iBest].m_Capacity;
				m_StagingPool.RemoveAtSwap(iBest);
			}
		}
	}

	if (Upload.m_StagingBuffer == VK_NULL_HANDLE)
	{
		// Round pooled buffers up so they still fit when the upload size changes from frame to frame
		const VkDeviceSize Capacity = bPooled ? FMath::CeilPowerOfTwo(FMax(VkDeviceSize(Size), F_VULKAN_STAGING_POOL_MIN_SIZE)) : VkDeviceSize(Size);
		if (!CreateStagingBuffer(Capacity, Upload.m_StagingBuffer, Upload.m_StagingAllocation))
			return;

		Upload.m_StagingCapacity = bPooled ? Capacity : 0;
	}

	FMemory::Copy(Upload.m_StagingAllocation.m_pMappedData, pData, Size);

	FCriticalSectionScope<FMutex> Lock(m_Mutex);
	m_QueuedBufferUploads.PushBack(Upload);
}

// ----------------------------------------------------------------
// Function:	UploadTextureData
// Description:	Stage a full mip level upload on the target texture
// ----------------------------------------------------------------
void FGpuTransferManager_Vulkan::UploadTextureData(FGpuTexture* pDest, const void* pData, int MipLevel, int Layer)
{
	FGpuTexture_Vulkan* pTextureVulkan = static_cast<FGpuTexture_Vulkan*>(pDest);
	const int BytesPerPixel = FGpuTexture::GetFormatBytesPerPixel(pDest->GetFormat());

	// Serialize against FlushQueuedUploads which reads the pending-upload state of this texture on the GPU thread
	FCriticalSectionScope<FMutex> Lock(m_Mutex);
	pTextureVulkan->StageUpload(pData, BytesPerPixel, MipLevel, Layer, 1);

	RegisterPendingTexture(pTextureVulkan);
}

// ----------------------------------------------------------------
// Function:	UploadTextureSubData
// Description:	Create a staging buffer for the sub-region and queue the copy
// ----------------------------------------------------------------
void FGpuTransferManager_Vulkan::UploadTextureSubData(FGpuTexture* pDest, const void* pData, int SrcRowPitch, int x, int y, int Width, int Height, int MipLevel, int Layer)
{
	FGpuTexture_Vulkan* pTextureVulkan = static_cast<FGpuTexture_Vulkan*>(pDest);

	const int BytesPerPixel = FGpuTexture::GetFormatBytesPerPixel(pDest->GetFormat());
	const VkDeviceSize StagingSize = VkDeviceSize(Width) * Height * BytesPerPixel;

	VkBuffer StagingBuffer = VK_NULL_HANDLE;
	FGpuAllocation StagingAllocation;
	if (!CreateStagingBuffer(StagingSize, StagingBuffer, StagingAllocation))
		return;

	// Copy row by row if the source pitch differs from the tightly-packed width
	const int DestRowPitch = Width * BytesPerPixel;
	if (SrcRowPitch == DestRowPitch)
	{
		FMemory::Copy(StagingAllocation.m_pMappedData, pData, StagingSize);
	}
	else
	{
		uint8* pDst = static_cast<uint8*>(StagingAllocation.m_pMappedData);
		const uint8* pSrc = static_cast<const uint8*>(pData);
		for (int iRow = 0; iRow < Height; iRow++)
		{
			FMemory::Copy(pDst + iRow * DestRowPitch, pSrc + iRow * SrcRowPitch, DestRowPitch);
		}
	}

	// Queue the sub-region copy command
	LSubRegionUpload SubRegionUpload{};
	SubRegionUpload.m_StagingBuffer = StagingBuffer;
	SubRegionUpload.m_StagingAllocation = StagingAllocation;
	SubRegionUpload.m_pTexture = pTextureVulkan;
	SubRegionUpload.m_OffsetX = x;
	SubRegionUpload.m_OffsetY = y;
	SubRegionUpload.m_Width = Width;
	SubRegionUpload.m_Height = Height;
	SubRegionUpload.m_MipLevel = MipLevel;
	SubRegionUpload.m_Layer = Layer;

	FCriticalSectionScope<FMutex> Lock(m_Mutex);
	m_QueuedSubRegionUploads.PushBack(SubRegionUpload);
}

// ----------------------------------------------------------------
// Function:	QueueInitialBuffer
// Description:	N/A
// ----------------------------------------------------------------
void FGpuTransferManager_Vulkan::QueueInitialBuffer(FGpuBuffer* pBuffer)
{
	FGpuBuffer_Vulkan* pBufferVulkan = FGpuBuffer_Vulkan::Get(pBuffer);
	FArray<LQueuedBufferUpload> Uploads;
	{
		FCriticalSectionScope<FMutex> Lock(m_Mutex);
		for (int iUpload = 0; iUpload < m_QueuedBufferUploads.GetNum();)
		{
			if (m_QueuedBufferUploads[iUpload].m_DestinationBuffer != pBufferVulkan->GetBuffer())
			{
				iUpload++;
				continue;
			}

			Uploads.PushBack(FMove(m_QueuedBufferUploads[iUpload]));
			m_QueuedBufferUploads.RemoveAtSwap(iUpload);
		}
	}

	F_ASSERT(Uploads.IsNonEmpty());
	BeginInitialBatch();
	const VkCommandBuffer CommandBuffer = m_CommandPools[m_RecordingBatch.m_iCommandPool].m_CommandBuffer;
	for (const LQueuedBufferUpload& Upload : Uploads)
	{
		VkBufferCopy CopyRegion{};
		CopyRegion.srcOffset = 0;
		CopyRegion.dstOffset = Upload.m_DestinationOffset;
		CopyRegion.size = Upload.m_Size;
		vkCmdCopyBuffer(CommandBuffer, Upload.m_StagingBuffer, Upload.m_DestinationBuffer, 1, &CopyRegion);
		m_RecordingBatch.m_StagingReleases.PushBack({ Upload.m_StagingBuffer, Upload.m_StagingAllocation });

		if (m_pContext->GetTransferQueueFamily() != m_pContext->GetGraphicsQueueFamily())
		{
			VkBufferMemoryBarrier2 Barrier{};
			Barrier.sType = VK_STRUCTURE_TYPE_BUFFER_MEMORY_BARRIER_2;
			Barrier.srcStageMask = VK_PIPELINE_STAGE_2_COPY_BIT;
			Barrier.srcAccessMask = VK_ACCESS_2_TRANSFER_WRITE_BIT;
			Barrier.dstStageMask = VK_PIPELINE_STAGE_2_NONE;
			Barrier.dstAccessMask = VK_ACCESS_2_NONE;
			Barrier.srcQueueFamilyIndex = m_pContext->GetTransferQueueFamily();
			Barrier.dstQueueFamilyIndex = m_pContext->GetGraphicsQueueFamily();
			Barrier.buffer = Upload.m_DestinationBuffer;
			Barrier.offset = Upload.m_DestinationOffset;
			Barrier.size = Upload.m_Size;

			VkDependencyInfo DependencyInfo{};
			DependencyInfo.sType = VK_STRUCTURE_TYPE_DEPENDENCY_INFO;
			DependencyInfo.bufferMemoryBarrierCount = 1;
			DependencyInfo.pBufferMemoryBarriers = &Barrier;
			vkCmdPipelineBarrier2(CommandBuffer, &DependencyInfo);
			m_RecordingBatch.m_BufferAcquires.PushBack({ Upload.m_DestinationBuffer, Upload.m_DestinationOffset, Upload.m_Size });
		}
	}

	m_RecordingBatch.m_Resources.PushBack(pBufferVulkan);
}

// ----------------------------------------------------------------
// Function:	QueueInitialTexture
// Description:	N/A
// ----------------------------------------------------------------
void FGpuTransferManager_Vulkan::QueueInitialTexture(FGpuTexture* pTexture)
{
	FGpuTexture_Vulkan* pTextureVulkan = static_cast<FGpuTexture_Vulkan*>(pTexture);
	F_UNUSED bool bRemoved = false;
	{
		FCriticalSectionScope<FMutex> Lock(m_Mutex);
		for (int iTexture = 0; iTexture < m_PendingTextureUploads.GetNum(); iTexture++)
		{
			if (m_PendingTextureUploads[iTexture] != pTextureVulkan)
				continue;

			m_PendingTextureUploads.RemoveAtSwap(iTexture);
			bRemoved = true;
			break;
		}
	}
	F_ASSERT(bRemoved);

	BeginInitialBatch();
	const VkCommandBuffer CommandBuffer = m_CommandPools[m_RecordingBatch.m_iCommandPool].m_CommandBuffer;
	pTextureVulkan->FlushInitialUploads(CommandBuffer, m_RecordingBatch.m_StagingReleases, m_pContext->GetTransferQueueFamily(), m_pContext->GetGraphicsQueueFamily());
	if (m_pContext->GetTransferQueueFamily() != m_pContext->GetGraphicsQueueFamily())
		m_RecordingBatch.m_TextureAcquires.PushBack({ pTextureVulkan->GetImage(), pTextureVulkan->GetAspectFlags() });
	m_RecordingBatch.m_Resources.PushBack(pTextureVulkan);
}

// ----------------------------------------------------------------
// Function:	SubmitInitialResources
// Description:	Submit the initial-resource transfer batch recorded during admission
// ----------------------------------------------------------------
void FGpuTransferManager_Vulkan::SubmitInitialResources()
{
	if (m_RecordingBatch.m_Resources.IsEmpty())
		return;

	F_ASSERT(m_RecordingBatch.m_iCommandPool >= 0 && m_RecordingBatch.m_iCommandPool < m_CommandPools.GetNum());
	const VkCommandBuffer CommandBuffer = m_CommandPools[m_RecordingBatch.m_iCommandPool].m_CommandBuffer;
	vkEndCommandBuffer(CommandBuffer);
	m_RecordingBatch.m_TimelineValue = ++m_TransferTimelineValue;

	VkCommandBufferSubmitInfo CommandBufferInfo{};
	CommandBufferInfo.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_SUBMIT_INFO;
	CommandBufferInfo.commandBuffer = CommandBuffer;

	VkSemaphoreSubmitInfo SignalInfo{};
	SignalInfo.sType = VK_STRUCTURE_TYPE_SEMAPHORE_SUBMIT_INFO;
	SignalInfo.semaphore = m_TransferTimelineSemaphore;
	SignalInfo.value = m_RecordingBatch.m_TimelineValue;
	SignalInfo.stageMask = VK_PIPELINE_STAGE_2_ALL_COMMANDS_BIT;

	VkSubmitInfo2 SubmitInfo{};
	SubmitInfo.sType = VK_STRUCTURE_TYPE_SUBMIT_INFO_2;
	SubmitInfo.commandBufferInfoCount = 1;
	SubmitInfo.pCommandBufferInfos = &CommandBufferInfo;
	SubmitInfo.signalSemaphoreInfoCount = 1;
	SubmitInfo.pSignalSemaphoreInfos = &SignalInfo;

	// A lost device leaves the batch in flight until the drain at shutdown
	const VkResult SubmitResult = vkQueueSubmit2(m_pContext->GetTransferQueue(), 1, &SubmitInfo, VK_NULL_HANDLE);
	if (SubmitResult == VK_ERROR_DEVICE_LOST)
		m_pContext->SetDeviceLost("vkQueueSubmit2");
	else if (SubmitResult != VK_SUCCESS)
		FLog::FatalError("[VulkanDrv] Initial-resource transfer submission failed");

	m_InitialBatches.Push(FMove(m_RecordingBatch));
	m_RecordingBatch = {};
}

// ----------------------------------------------------------------
// Function:	PollCompletedInitialResources
// Description:	N/A
// ----------------------------------------------------------------
void FGpuTransferManager_Vulkan::PollCompletedInitialResources(FArray<FGpuNativeResource*>& rCompleted)
{
	rCompleted.Append(m_CompletedInitialResources);
	m_CompletedInitialResources.Clear();

	uint64 CompletedValue = 0;
	vkGetSemaphoreCounterValue(m_pContext->GetDevice(), m_TransferTimelineSemaphore, &CompletedValue);
	while (m_InitialBatches.IsNonEmpty() && m_InitialBatches.GetFirst().m_TimelineValue <= CompletedValue)
	{
		LInitialBatch Batch = m_InitialBatches.Pop();
		m_GraphicsWaitValue = FMax(m_GraphicsWaitValue, Batch.m_TimelineValue);
		for (LInitialBufferAcquire& Acquire : Batch.m_BufferAcquires)
			m_PendingBufferAcquires.PushBack(FMove(Acquire));
		for (LInitialTextureAcquire& Acquire : Batch.m_TextureAcquires)
			m_PendingTextureAcquires.PushBack(FMove(Acquire));
		ReleaseStaging(Batch.m_StagingReleases);
		RecycleCommandPool(Batch);
		rCompleted.Append(Batch.m_Resources);
	}
}

// ----------------------------------------------------------------
// Function:	DrainInitialResources
// Description:	N/A
// ----------------------------------------------------------------
void FGpuTransferManager_Vulkan::DrainInitialResources()
{
	SubmitInitialResources();
	vkDeviceWaitIdle(m_pContext->GetDevice());

	while (m_InitialBatches.IsNonEmpty())
	{
		LInitialBatch Batch = m_InitialBatches.Pop();
		ReleaseStaging(Batch.m_StagingReleases);
		RecycleCommandPool(Batch);
		m_CompletedInitialResources.Append(Batch.m_Resources);
	}

	DestroyCommandPools();

	// Teardown never records another graphics command buffer, so completed resources need no graphics acquire barrier
	m_PendingBufferAcquires.Clear();
	m_PendingTextureAcquires.Clear();
	m_GraphicsWaitValue = 0;
}

// ----------------------------------------------------------------
// Function:	FlushInitialResourceAcquires
// Description:	Acquire completed resources for graphics ownership
// ----------------------------------------------------------------
void FGpuTransferManager_Vulkan::FlushInitialResourceAcquires(VkCommandBuffer CommandBuffer)
{
	if (m_PendingBufferAcquires.IsEmpty() && m_PendingTextureAcquires.IsEmpty())
		return;

	FArray<VkBufferMemoryBarrier2> BufferBarriers;
	for (const LInitialBufferAcquire& Acquire : m_PendingBufferAcquires)
	{
		VkBufferMemoryBarrier2 Barrier{};
		Barrier.sType = VK_STRUCTURE_TYPE_BUFFER_MEMORY_BARRIER_2;
		Barrier.srcStageMask = VK_PIPELINE_STAGE_2_NONE;
		Barrier.srcAccessMask = VK_ACCESS_2_NONE;
		Barrier.dstStageMask = VK_PIPELINE_STAGE_2_ALL_COMMANDS_BIT;
		Barrier.dstAccessMask = VK_ACCESS_2_MEMORY_READ_BIT;
		Barrier.srcQueueFamilyIndex = m_pContext->GetTransferQueueFamily();
		Barrier.dstQueueFamilyIndex = m_pContext->GetGraphicsQueueFamily();
		Barrier.buffer = Acquire.m_Buffer;
		Barrier.offset = Acquire.m_Offset;
		Barrier.size = Acquire.m_Size;
		BufferBarriers.PushBack(Barrier);
	}

	FArray<VkImageMemoryBarrier2> ImageBarriers;
	for (const LInitialTextureAcquire& Acquire : m_PendingTextureAcquires)
	{
		VkImageMemoryBarrier2 Barrier{};
		Barrier.sType = VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER_2;
		Barrier.srcStageMask = VK_PIPELINE_STAGE_2_NONE;
		Barrier.srcAccessMask = VK_ACCESS_2_NONE;
		Barrier.dstStageMask = VK_PIPELINE_STAGE_2_ALL_COMMANDS_BIT;
		Barrier.dstAccessMask = VK_ACCESS_2_SHADER_READ_BIT;
		Barrier.oldLayout = VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL;
		Barrier.newLayout = VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL;
		Barrier.srcQueueFamilyIndex = m_pContext->GetTransferQueueFamily();
		Barrier.dstQueueFamilyIndex = m_pContext->GetGraphicsQueueFamily();
		Barrier.image = Acquire.m_Image;
		Barrier.subresourceRange.aspectMask = Acquire.m_AspectFlags;
		Barrier.subresourceRange.baseMipLevel = 0;
		Barrier.subresourceRange.levelCount = VK_REMAINING_MIP_LEVELS;
		Barrier.subresourceRange.baseArrayLayer = 0;
		Barrier.subresourceRange.layerCount = VK_REMAINING_ARRAY_LAYERS;
		ImageBarriers.PushBack(Barrier);
	}

	VkDependencyInfo DependencyInfo{};
	DependencyInfo.sType = VK_STRUCTURE_TYPE_DEPENDENCY_INFO;
	DependencyInfo.bufferMemoryBarrierCount = BufferBarriers.GetNum();
	DependencyInfo.pBufferMemoryBarriers = BufferBarriers.GetPtr();
	DependencyInfo.imageMemoryBarrierCount = ImageBarriers.GetNum();
	DependencyInfo.pImageMemoryBarriers = ImageBarriers.GetPtr();
	vkCmdPipelineBarrier2(CommandBuffer, &DependencyInfo);
	m_PendingBufferAcquires.Clear();
	m_PendingTextureAcquires.Clear();
}

// ----------------------------------------------------------------
// Function:	TakeInitialResourceWaitValue
// Description:	N/A
// ----------------------------------------------------------------
uint64 FGpuTransferManager_Vulkan::TakeInitialResourceWaitValue()
{
	const uint64 WaitValue = m_GraphicsWaitValue;
	m_GraphicsWaitValue = 0;

	return WaitValue;
}

// ----------------------------------------------------------------
// Function:	RegisterPendingTexture
// Description:	N/A
// ----------------------------------------------------------------
void FGpuTransferManager_Vulkan::RegisterPendingTexture(FGpuTexture_Vulkan* pTexture)
{
	FCriticalSectionScope<FMutex> Lock(m_Mutex);

	// Avoid double-registration
	for (int iTexture = 0; iTexture < m_PendingTextureUploads.GetNum(); iTexture++)
	{
		if (m_PendingTextureUploads[iTexture] == pTexture)
			return;
	}

	m_PendingTextureUploads.PushBack(pTexture);
}

// ----------------------------------------------------------------
// Function:	FlushQueuedUploads
// Description:	Execute all pending buffer and texture copies into CommandBuffer
// ----------------------------------------------------------------
void FGpuTransferManager_Vulkan::FlushQueuedUploads(VkCommandBuffer CommandBuffer, uint64 SubmitId)
{
	FCriticalSectionScope<FMutex> Lock(m_Mutex);

	// Flush all queued buffer uploads
	for (int iUpload = 0; iUpload < m_QueuedBufferUploads.GetNum(); iUpload++)
	{
		LQueuedBufferUpload& rUpload = m_QueuedBufferUploads[iUpload];

		// Transition: general -> transfer-dst
		VkBufferMemoryBarrier2 BufferBarrier{};
		BufferBarrier.sType = VK_STRUCTURE_TYPE_BUFFER_MEMORY_BARRIER_2;
		BufferBarrier.srcStageMask = VK_PIPELINE_STAGE_2_ALL_COMMANDS_BIT;
		BufferBarrier.srcAccessMask = VK_ACCESS_2_MEMORY_READ_BIT | VK_ACCESS_2_MEMORY_WRITE_BIT;
		BufferBarrier.dstStageMask = VK_PIPELINE_STAGE_2_COPY_BIT;
		BufferBarrier.dstAccessMask = VK_ACCESS_2_TRANSFER_WRITE_BIT;
		BufferBarrier.buffer = rUpload.m_DestinationBuffer;
		BufferBarrier.offset = rUpload.m_DestinationOffset;
		BufferBarrier.size = rUpload.m_Size;

		VkDependencyInfo DependencyInfo{};
		DependencyInfo.sType = VK_STRUCTURE_TYPE_DEPENDENCY_INFO;
		DependencyInfo.bufferMemoryBarrierCount = 1;
		DependencyInfo.pBufferMemoryBarriers = &BufferBarrier;
		vkCmdPipelineBarrier2(CommandBuffer, &DependencyInfo);

		VkBufferCopy CopyRegion{};
		CopyRegion.srcOffset = 0;
		CopyRegion.dstOffset = rUpload.m_DestinationOffset;
		CopyRegion.size = rUpload.m_Size;
		vkCmdCopyBuffer(CommandBuffer, rUpload.m_StagingBuffer, rUpload.m_DestinationBuffer, 1, &CopyRegion);
	}

	// Make the copies visible to every later reader, uploads also fill constant, storage and indirect buffers
	if (m_QueuedBufferUploads.GetNum() > 0)
	{
		VkMemoryBarrier2 MemoryBarrier{};
		MemoryBarrier.sType = VK_STRUCTURE_TYPE_MEMORY_BARRIER_2;
		MemoryBarrier.srcStageMask = VK_PIPELINE_STAGE_2_COPY_BIT;
		MemoryBarrier.srcAccessMask = VK_ACCESS_2_TRANSFER_WRITE_BIT;
		MemoryBarrier.dstStageMask = VK_PIPELINE_STAGE_2_ALL_COMMANDS_BIT;
		MemoryBarrier.dstAccessMask = VK_ACCESS_2_MEMORY_READ_BIT | VK_ACCESS_2_MEMORY_WRITE_BIT;

		VkDependencyInfo DependencyInfo{};
		DependencyInfo.sType = VK_STRUCTURE_TYPE_DEPENDENCY_INFO;
		DependencyInfo.memoryBarrierCount = 1;
		DependencyInfo.pMemoryBarriers = &MemoryBarrier;
		vkCmdPipelineBarrier2(CommandBuffer, &DependencyInfo);
	}

	// Return pooled staging buffers for reuse once SubmitId completes and release the rest after recording copies
	for (int iUpload = 0; iUpload < m_QueuedBufferUploads.GetNum(); iUpload++)
	{
		LQueuedBufferUpload& rUpload = m_QueuedBufferUploads[iUpload];
		if (rUpload.m_StagingCapacity > 0)
			m_StagingPool.PushBack({ rUpload.m_StagingBuffer, rUpload.m_StagingAllocation, rUpload.m_StagingCapacity, SubmitId });
		else
			m_pContext->EnqueueStagingRelease(rUpload.m_StagingBuffer, rUpload.m_StagingAllocation);
	}
	m_QueuedBufferUploads.Clear();

	// Destroy pooled staging buffers unused for a while, Dispatch already waited for the submissions that read them
	for (int iStaging = 0; iStaging < m_StagingPool.GetNum();)
	{
		LPooledStaging& rStaging = m_StagingPool[iStaging];
		if (rStaging.m_SubmitId + F_VULKAN_STAGING_POOL_MAX_AGE >= SubmitId)
		{
			iStaging++;
			continue;
		}

		vkDestroyBuffer(m_pContext->GetDevice(), rStaging.m_Buffer, nullptr);
		m_pContext->GetMemoryAllocator().Free(rStaging.m_Allocation);
		m_StagingPool.RemoveAtSwap(iStaging);
	}

	// Flush sub-region texture uploads
	for (int iUpload = 0; iUpload < m_QueuedSubRegionUploads.GetNum(); iUpload++)
	{
		LSubRegionUpload& rUpload = m_QueuedSubRegionUploads[iUpload];
		FGpuTexture_Vulkan* pTextureVulkan = rUpload.m_pTexture;

		// Transition to TRANSFER_DST if not already there
		if (pTextureVulkan->GetCurrentLayout() != VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL)
		{
			VkImageMemoryBarrier2 Barrier{};
			Barrier.sType = VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER_2;
			Barrier.srcStageMask = VK_PIPELINE_STAGE_2_ALL_COMMANDS_BIT;
			Barrier.srcAccessMask = VK_ACCESS_2_MEMORY_READ_BIT | VK_ACCESS_2_MEMORY_WRITE_BIT;
			Barrier.dstStageMask = VK_PIPELINE_STAGE_2_COPY_BIT;
			Barrier.dstAccessMask = VK_ACCESS_2_TRANSFER_WRITE_BIT;
			Barrier.oldLayout = pTextureVulkan->GetCurrentLayout();
			Barrier.newLayout = VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL;
			Barrier.image = pTextureVulkan->GetImage();
			Barrier.subresourceRange.aspectMask = pTextureVulkan->GetAspectFlags();
			Barrier.subresourceRange.baseMipLevel = rUpload.m_MipLevel;
			Barrier.subresourceRange.levelCount = 1;
			Barrier.subresourceRange.baseArrayLayer = rUpload.m_Layer;
			Barrier.subresourceRange.layerCount = 1;

			VkDependencyInfo DependencyInfo{};
			DependencyInfo.sType = VK_STRUCTURE_TYPE_DEPENDENCY_INFO;
			DependencyInfo.imageMemoryBarrierCount = 1;
			DependencyInfo.pImageMemoryBarriers = &Barrier;
			vkCmdPipelineBarrier2(CommandBuffer, &DependencyInfo);
			pTextureVulkan->SetCurrentLayout(VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL);
		}

		VkBufferImageCopy CopyRegion{};
		CopyRegion.bufferOffset = 0;
		CopyRegion.bufferRowLength = rUpload.m_Width;
		CopyRegion.bufferImageHeight = rUpload.m_Height;
		CopyRegion.imageSubresource.aspectMask = pTextureVulkan->GetAspectFlags();
		CopyRegion.imageSubresource.mipLevel = rUpload.m_MipLevel;
		CopyRegion.imageSubresource.baseArrayLayer = rUpload.m_Layer;
		CopyRegion.imageSubresource.layerCount = 1;
		CopyRegion.imageOffset = { rUpload.m_OffsetX, rUpload.m_OffsetY, 0 };
		CopyRegion.imageExtent = { uint32(rUpload.m_Width), uint32(rUpload.m_Height), 1 };
		vkCmdCopyBufferToImage(CommandBuffer, rUpload.m_StagingBuffer, pTextureVulkan->GetImage(), VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, 1, &CopyRegion);

		// Transition back to shader read
		{
			VkImageMemoryBarrier2 Barrier{};
			Barrier.sType = VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER_2;
			Barrier.srcStageMask = VK_PIPELINE_STAGE_2_COPY_BIT;
			Barrier.srcAccessMask = VK_ACCESS_2_TRANSFER_WRITE_BIT;
			Barrier.dstStageMask = VK_PIPELINE_STAGE_2_FRAGMENT_SHADER_BIT | VK_PIPELINE_STAGE_2_VERTEX_SHADER_BIT | VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT;
			Barrier.dstAccessMask = VK_ACCESS_2_SHADER_READ_BIT;
			Barrier.oldLayout = VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL;
			Barrier.newLayout = VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL;
			Barrier.image = pTextureVulkan->GetImage();
			Barrier.subresourceRange.aspectMask = pTextureVulkan->GetAspectFlags();
			Barrier.subresourceRange.baseMipLevel = rUpload.m_MipLevel;
			Barrier.subresourceRange.levelCount = 1;
			Barrier.subresourceRange.baseArrayLayer = rUpload.m_Layer;
			Barrier.subresourceRange.layerCount = 1;

			VkDependencyInfo DependencyInfo{};
			DependencyInfo.sType = VK_STRUCTURE_TYPE_DEPENDENCY_INFO;
			DependencyInfo.imageMemoryBarrierCount = 1;
			DependencyInfo.pImageMemoryBarriers = &Barrier;
			vkCmdPipelineBarrier2(CommandBuffer, &DependencyInfo);
			pTextureVulkan->SetCurrentLayout(VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL);
		}

		m_pContext->EnqueueStagingRelease(rUpload.m_StagingBuffer, rUpload.m_StagingAllocation);
	}
	m_QueuedSubRegionUploads.Clear();

	// Flush staged texture uploads via FlushUploads of each texture
	for (int iTexture = 0; iTexture < m_PendingTextureUploads.GetNum(); iTexture++)
		m_PendingTextureUploads[iTexture]->FlushUploads(CommandBuffer);
	m_PendingTextureUploads.Clear();
}

// ----------------------------------------------------------------
// Function:	CreateStagingBuffer
// Description:	Create a host visible staging buffer bound to a dedicated mapped allocation
// ----------------------------------------------------------------
bool FGpuTransferManager_Vulkan::CreateStagingBuffer(VkDeviceSize Size, VkBuffer& rBuffer, FGpuAllocation& rAllocation)
{
	const VkDevice Device = m_pContext->GetDevice();

	VkBufferCreateInfo StagingBufferInfo{};
	StagingBufferInfo.sType = VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO;
	StagingBufferInfo.size = Size;
	StagingBufferInfo.usage = VK_BUFFER_USAGE_TRANSFER_SRC_BIT;
	StagingBufferInfo.sharingMode = VK_SHARING_MODE_EXCLUSIVE;

	if (vkCreateBuffer(Device, &StagingBufferInfo, nullptr, &rBuffer) != VK_SUCCESS)
	{
		FLog::Error("[VulkanDrv] CreateStagingBuffer: staging buffer creation failed");
		rBuffer = VK_NULL_HANDLE;
		return false;
	}

	VkMemoryRequirements MemoryRequirements{};
	vkGetBufferMemoryRequirements(Device, rBuffer, &MemoryRequirements);

	const VkMemoryPropertyFlags HostMemoryFlags = VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT;
	if (!m_pContext->GetMemoryAllocator().Allocate(MemoryRequirements, HostMemoryFlags, rAllocation))
	{
		FLog::Error("[VulkanDrv] CreateStagingBuffer: staging buffer memory allocation failed");
		vkDestroyBuffer(Device, rBuffer, nullptr);
		rBuffer = VK_NULL_HANDLE;
		return false;
	}

	vkBindBufferMemory(Device, rBuffer, rAllocation.m_Memory, 0);

	return true;
}

// ----------------------------------------------------------------
// Function:	BeginInitialBatch
// Description:	Lazily allocate and begin the transfer command buffer of this dispatch
// ----------------------------------------------------------------
void FGpuTransferManager_Vulkan::BeginInitialBatch()
{
	if (m_RecordingBatch.m_iCommandPool != -1)
		return;

	int iCommandPool = 0;
	while (iCommandPool < m_CommandPools.GetNum() && m_CommandPools[iCommandPool].m_bInFlight)
		iCommandPool++;

	if (iCommandPool == m_CommandPools.GetNum())
	{
		VkCommandPoolCreateInfo PoolInfo{};
		PoolInfo.sType = VK_STRUCTURE_TYPE_COMMAND_POOL_CREATE_INFO;
		PoolInfo.queueFamilyIndex = m_pContext->GetTransferQueueFamily();

		LCommandPool CommandPool;
		if (vkCreateCommandPool(m_pContext->GetDevice(), &PoolInfo, nullptr, &CommandPool.m_CommandPool) != VK_SUCCESS)
			FLog::FatalError("[VulkanDrv] Failed to create initial-resource transfer command pool");

		VkCommandBufferAllocateInfo AllocateInfo{};
		AllocateInfo.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO;
		AllocateInfo.commandPool = CommandPool.m_CommandPool;
		AllocateInfo.level = VK_COMMAND_BUFFER_LEVEL_PRIMARY;
		AllocateInfo.commandBufferCount = 1;
		if (vkAllocateCommandBuffers(m_pContext->GetDevice(), &AllocateInfo, &CommandPool.m_CommandBuffer) != VK_SUCCESS)
			FLog::FatalError("[VulkanDrv] Failed to allocate initial-resource transfer command buffer");

		iCommandPool = m_CommandPools.PushBack(FMove(CommandPool));
		m_nCommandPoolHighWater = FMax(m_nCommandPoolHighWater, m_CommandPools.GetNum());
		if (m_nCommandPoolHighWater > F_VULKAN_INITIAL_TRANSFER_POOL_WARNING_COUNT && !m_bCommandPoolWarningLogged)
		{
			FLog::Warning("[VulkanDrv] Initial resource transfer command-pool cache exceeded %d entries", F_VULKAN_INITIAL_TRANSFER_POOL_WARNING_COUNT);
			m_bCommandPoolWarningLogged = true;
		}
	}

	LCommandPool& rCommandPool = m_CommandPools[iCommandPool];
	F_ASSERT(!rCommandPool.m_bInFlight);
	rCommandPool.m_bInFlight = true;
	m_RecordingBatch.m_iCommandPool = iCommandPool;

	VkCommandBufferBeginInfo BeginInfo{};
	BeginInfo.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO;
	BeginInfo.flags = VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT;
	if (vkBeginCommandBuffer(rCommandPool.m_CommandBuffer, &BeginInfo) != VK_SUCCESS)
		FLog::FatalError("[VulkanDrv] Failed to begin initial-resource transfer command buffer");
}

// ----------------------------------------------------------------
// Function:	ReleaseStaging
// Description:	Release staging allocations after the transfer completed
// ----------------------------------------------------------------
void FGpuTransferManager_Vulkan::ReleaseStaging(FArray<FGpuStagingRelease_Vulkan>& rStagingReleases)
{
	const VkDevice Device = m_pContext->GetDevice();
	for (FGpuStagingRelease_Vulkan& Release : rStagingReleases)
	{
		vkDestroyBuffer(Device, Release.m_Buffer, nullptr);
		m_pContext->GetMemoryAllocator().Free(Release.m_Allocation);
	}
	rStagingReleases.Clear();
}

// ----------------------------------------------------------------
// Function:	RecycleCommandPool
// Description:	Reset a completed transfer command pool for reuse
// ----------------------------------------------------------------
void FGpuTransferManager_Vulkan::RecycleCommandPool(LInitialBatch& rBatch)
{
	F_ASSERT(rBatch.m_iCommandPool >= 0 && rBatch.m_iCommandPool < m_CommandPools.GetNum());
	LCommandPool& rCommandPool = m_CommandPools[rBatch.m_iCommandPool];
	F_ASSERT(rCommandPool.m_bInFlight);
	F_VERIFY(vkResetCommandPool(m_pContext->GetDevice(), rCommandPool.m_CommandPool, 0) == VK_SUCCESS);
	rCommandPool.m_bInFlight = false;
	rBatch.m_iCommandPool = -1;
}

// ----------------------------------------------------------------
// Function:	DestroyCommandPools
// Description:	Destroy cached initial-transfer command pools during teardown
// ----------------------------------------------------------------
void FGpuTransferManager_Vulkan::DestroyCommandPools()
{
	for (const LCommandPool& CommandPool : m_CommandPools)
	{
		F_ASSERT(!CommandPool.m_bInFlight);
		vkDestroyCommandPool(m_pContext->GetDevice(), CommandPool.m_CommandPool, nullptr);
	}
	m_CommandPools.Clear();
}
