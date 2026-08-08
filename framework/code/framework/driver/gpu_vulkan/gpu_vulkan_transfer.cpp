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
}

// ----------------------------------------------------------------
// Function:	~FGpuTransferManager_Vulkan
// Description:	N/A
// ----------------------------------------------------------------
FGpuTransferManager_Vulkan::~FGpuTransferManager_Vulkan()
{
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

	m_QueuedBufferUploads.Clear();
	m_QueuedSubRegionUploads.Clear();
	m_PendingTextureUploads.Clear();
}

// ----------------------------------------------------------------
// Function:	UploadBufferData
// Description:	Create a staging buffer, copy data in, queue a device-local copy
// ----------------------------------------------------------------
void FGpuTransferManager_Vulkan::UploadBufferData(FGpuBuffer* pDest, const void* pData, size_t Size, size_t Offset, bool /*bCycleGpuBuffer*/)
{
	FGpuBuffer_Vulkan* pDestBuffer = FGpuBuffer_Vulkan::Get(pDest);

	// Create staging buffer
	VkDevice Device = m_pContext->GetDevice();

	VkBufferCreateInfo StagingBufferInfo{};
	StagingBufferInfo.sType = VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO;
	StagingBufferInfo.size = Size;
	StagingBufferInfo.usage = VK_BUFFER_USAGE_TRANSFER_SRC_BIT;
	StagingBufferInfo.sharingMode = VK_SHARING_MODE_EXCLUSIVE;

	VkBuffer StagingBuffer = VK_NULL_HANDLE;
	if (vkCreateBuffer(Device, &StagingBufferInfo, nullptr, &StagingBuffer) != VK_SUCCESS)
	{
		FLog::Error("[VulkanDrv] UploadBufferData: staging buffer creation failed");
		return;
	}

	VkMemoryRequirements MemoryRequirements{};
	vkGetBufferMemoryRequirements(Device, StagingBuffer, &MemoryRequirements);

	FGpuAllocation StagingAllocation;
	const VkMemoryPropertyFlags HostMemoryFlags = VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT;
	if (!m_pContext->GetMemoryAllocator().Allocate(MemoryRequirements, HostMemoryFlags, StagingAllocation))
	{
		FLog::Error("[VulkanDrv] UploadBufferData: staging buffer memory allocation failed");
		vkDestroyBuffer(Device, StagingBuffer, nullptr);
		return;
	}

	vkBindBufferMemory(Device, StagingBuffer, StagingAllocation.m_Memory, 0);
	FMemory::Copy(StagingAllocation.m_pMappedData, pData, Size);

	FCriticalSectionScope<FMutex> Lock(m_Mutex);
	LQueuedBufferUpload Upload{};
	Upload.m_StagingBuffer = StagingBuffer;
	Upload.m_StagingAllocation = StagingAllocation;
	Upload.m_DestinationBuffer = pDestBuffer->GetBuffer();
	Upload.m_DestinationOffset = Offset;
	Upload.m_Size = Size;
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

	// Serialize against FlushQueuedUploads which reads this texture's pending-upload state on the GPU thread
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

	VkDevice Device = m_pContext->GetDevice();

	VkBufferCreateInfo StagingBufferInfo{};
	StagingBufferInfo.sType = VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO;
	StagingBufferInfo.size = StagingSize;
	StagingBufferInfo.usage = VK_BUFFER_USAGE_TRANSFER_SRC_BIT;
	StagingBufferInfo.sharingMode = VK_SHARING_MODE_EXCLUSIVE;

	VkBuffer StagingBuffer = VK_NULL_HANDLE;
	if (vkCreateBuffer(Device, &StagingBufferInfo, nullptr, &StagingBuffer) != VK_SUCCESS)
	{
		FLog::Error("[VulkanDrv] UploadTextureSubData: staging buffer creation failed");
		return;
	}

	VkMemoryRequirements MemoryRequirements{};
	vkGetBufferMemoryRequirements(Device, StagingBuffer, &MemoryRequirements);

	FGpuAllocation StagingAllocation;
	const VkMemoryPropertyFlags HostMemoryFlags = VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT;
	if (!m_pContext->GetMemoryAllocator().Allocate(MemoryRequirements, HostMemoryFlags, StagingAllocation))
	{
		FLog::Error("[VulkanDrv] UploadTextureSubData: memory allocation failed");
		vkDestroyBuffer(Device, StagingBuffer, nullptr);
		return;
	}

	vkBindBufferMemory(Device, StagingBuffer, StagingAllocation.m_Memory, 0);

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
void FGpuTransferManager_Vulkan::FlushQueuedUploads(VkCommandBuffer CommandBuffer)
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

	// Release buffer staging resources after recording copies
	for (int iUpload = 0; iUpload < m_QueuedBufferUploads.GetNum(); iUpload++)
	{
		LQueuedBufferUpload& rUpload = m_QueuedBufferUploads[iUpload];
		m_pContext->EnqueueStagingRelease(rUpload.m_StagingBuffer, rUpload.m_StagingAllocation);
	}
	m_QueuedBufferUploads.Clear();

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

	// Flush staged texture uploads via the textures' own FlushUploads
	for (int iTexture = 0; iTexture < m_PendingTextureUploads.GetNum(); iTexture++)
		m_PendingTextureUploads[iTexture]->FlushUploads(CommandBuffer);
	m_PendingTextureUploads.Clear();
}
