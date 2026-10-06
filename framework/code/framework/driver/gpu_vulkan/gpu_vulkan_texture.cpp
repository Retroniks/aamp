// ----------------------------------------------------------------
// File: gpu_vulkan_texture.cpp
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#include <framework/base/memory/memory.h>
#include "gpu_vulkan_texture.h"
#include "gpu_vulkan_context.h"
#include "gpu_vulkan_translation.h"

// ----------------------------------------------------------------
// Function:	FGpuTexture_Vulkan
// Description:	N/A
// ----------------------------------------------------------------
FGpuTexture_Vulkan::FGpuTexture_Vulkan(FGpuContext_Vulkan* pContext, const FGpuTextureDesc& Desc)
	: FGpuTexture(Desc)
	, m_pContext(pContext)
	, m_Device(pContext->GetDevice())
	, m_VulkanFormat(FGpuTranslation_Vulkan::ToFormat(Desc.m_Format))
{
	const int Depth = m_Type == F_GPU_TEXTURE_3D ? int(m_Depth) : 1;
	const int nMipLevels = HasMipmaps() ? GetNumMipLevels(m_Width, m_Height, Depth) : 1;
	if (IsStorageRW())
	{
		VkFormatProperties FormatProperties{};
		vkGetPhysicalDeviceFormatProperties(pContext->GetPhysicalDevice(), m_VulkanFormat, &FormatProperties);
		if (!(FormatProperties.optimalTilingFeatures & VK_FORMAT_FEATURE_STORAGE_IMAGE_BIT))
		{
			FLog::Error("[VulkanDrv] Texture format does not support storage images");
			return;
		}
	}

	// Determine usage flags
	VkImageUsageFlags UsageFlags = VK_IMAGE_USAGE_TRANSFER_DST_BIT | VK_IMAGE_USAGE_SAMPLED_BIT;
	if (IsDepthTexture())
	{
		UsageFlags |= VK_IMAGE_USAGE_DEPTH_STENCIL_ATTACHMENT_BIT;
	}
	else
	{
		UsageFlags |= VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT;
		UsageFlags |= VK_IMAGE_USAGE_TRANSFER_SRC_BIT;
		if (IsStorageRW())
			UsageFlags |= VK_IMAGE_USAGE_STORAGE_BIT;
	}

	// Determine layer count
	uint32 LayerCount = 1;
	if (m_Type == F_GPU_TEXTURE_CUBE)
		LayerCount = F_GPU_CUBE_FACE_COUNT;
	else if (m_Type == F_GPU_TEXTURE_2D_ARRAY)
		LayerCount = m_Depth;

	VkImageCreateInfo ImageInfo{};
	ImageInfo.sType = VK_STRUCTURE_TYPE_IMAGE_CREATE_INFO;
	ImageInfo.imageType = m_Type == F_GPU_TEXTURE_3D ? VK_IMAGE_TYPE_3D : VK_IMAGE_TYPE_2D;
	ImageInfo.format = m_VulkanFormat;
	ImageInfo.extent.width = m_Width;
	ImageInfo.extent.height = m_Height;
	ImageInfo.extent.depth = m_Type == F_GPU_TEXTURE_3D ? Depth : 1;
	ImageInfo.mipLevels = nMipLevels;
	ImageInfo.arrayLayers = LayerCount;
	ImageInfo.samples = VK_SAMPLE_COUNT_1_BIT;
	ImageInfo.tiling = VK_IMAGE_TILING_OPTIMAL;
	ImageInfo.usage = UsageFlags;
	ImageInfo.sharingMode = VK_SHARING_MODE_EXCLUSIVE;
	ImageInfo.initialLayout = VK_IMAGE_LAYOUT_UNDEFINED;
	if (m_Type == F_GPU_TEXTURE_CUBE)
		ImageInfo.flags = VK_IMAGE_CREATE_CUBE_COMPATIBLE_BIT;

	if (vkCreateImage(m_Device, &ImageInfo, nullptr, &m_Image) != VK_SUCCESS)
	{
		FLog::Error("[VulkanDrv] vkCreateImage failed");
		return;
	}

	VkMemoryRequirements MemoryRequirements{};
	vkGetImageMemoryRequirements(m_Device, m_Image, &MemoryRequirements);

	if (!pContext->GetMemoryAllocator().Allocate(MemoryRequirements, VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT, m_Allocation))
	{
		FLog::Error("[VulkanDrv] Image memory allocation failed");
		return;
	}

	vkBindImageMemory(m_Device, m_Image, m_Allocation.m_Memory, 0);

	// Create image view
	VkImageViewCreateInfo ImageViewInfo{};
	ImageViewInfo.sType = VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO;
	ImageViewInfo.image = m_Image;
	ImageViewInfo.viewType = FGpuTranslation_Vulkan::ToImageViewType(m_Type);
	ImageViewInfo.format = m_VulkanFormat;
	ImageViewInfo.subresourceRange.aspectMask = GetAspectFlags();
	ImageViewInfo.subresourceRange.baseMipLevel = 0;
	ImageViewInfo.subresourceRange.levelCount = nMipLevels;
	ImageViewInfo.subresourceRange.baseArrayLayer = 0;
	ImageViewInfo.subresourceRange.layerCount = LayerCount;

	if (vkCreateImageView(m_Device, &ImageViewInfo, nullptr, &m_ImageView) != VK_SUCCESS)
	{
		FLog::Error("[VulkanDrv] vkCreateImageView failed");
		return;
	}

	if (IsStorageRW())
	{
		ImageViewInfo.viewType = VK_IMAGE_VIEW_TYPE_2D;
		ImageViewInfo.subresourceRange.levelCount = 1;
		ImageViewInfo.subresourceRange.layerCount = 1;
		for (int iMip = 0; iMip < nMipLevels; iMip++)
		{
			ImageViewInfo.subresourceRange.baseMipLevel = iMip;
			if (vkCreateImageView(m_Device, &ImageViewInfo, nullptr, &m_aStorageImageViews[iMip]) != VK_SUCCESS)
			{
				FLog::Error("[VulkanDrv] Storage image view creation failed");
				return;
			}
		}
	}

	// Stage all provided mip levels for upload
	const int BytesPerPixel = GetFormatBytesPerPixel(m_Format);
	for (int iMip = 0; iMip < nMipLevels; iMip++)
	{
		if (Desc.m_aData[iMip] == nullptr)
			continue;

		if (m_Type == F_GPU_TEXTURE_CUBE)
		{
			const size_t FaceSize = GetMipWidth(iMip) * GetMipHeight(iMip) * BytesPerPixel;
			const uint8* pFaceData = static_cast<const uint8*>(Desc.m_aData[iMip]);
			for (int iFace = 0; iFace < F_GPU_CUBE_FACE_COUNT; iFace++)
				StageUpload(pFaceData + iFace * FaceSize, BytesPerPixel, iMip, iFace, 1);
		}
		else if (m_Type == F_GPU_TEXTURE_2D_ARRAY)
		{
			const size_t LayerSize = GetMipWidth(iMip) * GetMipHeight(iMip) * BytesPerPixel;
			const uint8* pLayerData = static_cast<const uint8*>(Desc.m_aData[iMip]);
			for (int iLayer = 0; iLayer < int(m_Depth); iLayer++)
				StageUpload(pLayerData + iLayer * LayerSize, BytesPerPixel, iMip, iLayer, 1);
		}
		else if (m_Type == F_GPU_TEXTURE_3D)
		{
			const int MipDepth = FMax(1, Depth >> iMip);
			StageUpload(Desc.m_aData[iMip], BytesPerPixel, iMip, 0, MipDepth);
		}
		else
		{
			StageUpload(Desc.m_aData[iMip], BytesPerPixel, iMip, 0, 1);
		}
	}
}

// ----------------------------------------------------------------
// Function:	~FGpuTexture_Vulkan
// Description:	N/A
// ----------------------------------------------------------------
FGpuTexture_Vulkan::~FGpuTexture_Vulkan()
{
	// Release any remaining staging buffers
	for (int iUpload = 0; iUpload < m_nPendingUploads; iUpload++)
	{
		LPendingUpload& rUpload = m_aPendingUploads[iUpload];
		if (rUpload.m_StagingBuffer != VK_NULL_HANDLE)
		{
			vkDestroyBuffer(m_Device, rUpload.m_StagingBuffer, nullptr);
			m_pContext->GetMemoryAllocator().Free(rUpload.m_StagingAllocation);
		}
	}

	for (int iMip = 0; iMip < F_GPU_MAX_MIP_LEVELS; iMip++)
	{
		if (m_aStorageImageViews[iMip] != VK_NULL_HANDLE)
		{
			vkDestroyImageView(m_Device, m_aStorageImageViews[iMip], nullptr);
			m_aStorageImageViews[iMip] = VK_NULL_HANDLE;
		}
	}

	if (m_ImageView != VK_NULL_HANDLE)
	{
		vkDestroyImageView(m_Device, m_ImageView, nullptr);
		m_ImageView = VK_NULL_HANDLE;
	}

	if (m_Image != VK_NULL_HANDLE)
	{
		vkDestroyImage(m_Device, m_Image, nullptr);
		m_Image = VK_NULL_HANDLE;
	}

	m_pContext->GetMemoryAllocator().Free(m_Allocation);
}

// ----------------------------------------------------------------
// Function:	Release
// Description:	N/A
// ----------------------------------------------------------------
void FGpuTexture_Vulkan::Release()
{
	m_pContext->Delete(this);
}

// ----------------------------------------------------------------
// Function:	IsValid
// Description:	N/A
// ----------------------------------------------------------------
bool FGpuTexture_Vulkan::IsValid() const
{
	if (m_Image == VK_NULL_HANDLE || m_ImageView == VK_NULL_HANDLE)
		return false;
	if (IsStorageRW() && m_aStorageImageViews[GetNumMipLevels() - 1] == VK_NULL_HANDLE)
		return false;

	return true;
}

// ----------------------------------------------------------------
// Function:	GetAspectFlags
// Description:	Return the aspect flags for this texture format
// ----------------------------------------------------------------
VkImageAspectFlags FGpuTexture_Vulkan::GetAspectFlags() const
{
	if (m_Format == F_GPU_TEXTURE_FORMAT_Z24_S8 || m_Format == F_GPU_TEXTURE_FORMAT_Z32F_S8)
		return VK_IMAGE_ASPECT_DEPTH_BIT | VK_IMAGE_ASPECT_STENCIL_BIT;
	if (IsDepthTexture())
		return VK_IMAGE_ASPECT_DEPTH_BIT;
	return VK_IMAGE_ASPECT_COLOR_BIT;
}

// ----------------------------------------------------------------
// Function:	Get
// Description:	N/A
// ----------------------------------------------------------------
FGpuTexture_Vulkan* FGpuTexture_Vulkan::Get(FGpuTexture* pTexture)
{
	return static_cast<FGpuTexture_Vulkan*>(ResolveTexture(pTexture));
}

// ----------------------------------------------------------------
// Function:	StageUpload
// Description:	Create a staging buffer and copy pixel data into it for later upload
// ----------------------------------------------------------------
void FGpuTexture_Vulkan::StageUpload(const void* pData, int BytesPerPixel, int MipLevel, int LayerOrDepthSlice, int DepthSliceCount)
{
	F_ASSERT(m_nPendingUploads < MAX_PENDING_UPLOADS);

	const size_t ByteSize = GetMipWidth(MipLevel) * GetMipHeight(MipLevel) * BytesPerPixel * DepthSliceCount;

	VkBufferCreateInfo StagingBufferInfo{};
	StagingBufferInfo.sType = VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO;
	StagingBufferInfo.size = ByteSize;
	StagingBufferInfo.usage = VK_BUFFER_USAGE_TRANSFER_SRC_BIT;
	StagingBufferInfo.sharingMode = VK_SHARING_MODE_EXCLUSIVE;

	LPendingUpload& rUpload = m_aPendingUploads[m_nPendingUploads];

	if (vkCreateBuffer(m_Device, &StagingBufferInfo, nullptr, &rUpload.m_StagingBuffer) != VK_SUCCESS)
	{
		FLog::Error("[VulkanDrv] Staging buffer creation failed");
		return;
	}

	VkMemoryRequirements MemoryRequirements{};
	vkGetBufferMemoryRequirements(m_Device, rUpload.m_StagingBuffer, &MemoryRequirements);

	const VkMemoryPropertyFlags HostMemoryFlags = VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT;
	if (!m_pContext->GetMemoryAllocator().Allocate(MemoryRequirements, HostMemoryFlags, rUpload.m_StagingAllocation))
	{
		FLog::Error("[VulkanDrv] Staging buffer memory allocation failed");
		vkDestroyBuffer(m_Device, rUpload.m_StagingBuffer, nullptr);
		rUpload.m_StagingBuffer = VK_NULL_HANDLE;
		return;
	}

	vkBindBufferMemory(m_Device, rUpload.m_StagingBuffer, rUpload.m_StagingAllocation.m_Memory, 0);

	FMemory::Copy(rUpload.m_StagingAllocation.m_pMappedData, pData, ByteSize);

	rUpload.m_MipLevel = MipLevel;
	rUpload.m_LayerOrDepthSlice = LayerOrDepthSlice;
	rUpload.m_DepthSliceCount = DepthSliceCount;
	m_nPendingUploads++;
}

// ----------------------------------------------------------------
// Function:	FlushUploads
// Description:	Transition image, copy all staged data, then transition to shader read
// ----------------------------------------------------------------
void FGpuTexture_Vulkan::FlushUploads(VkCommandBuffer CommandBuffer)
{
	FlushUploads(CommandBuffer, nullptr, VK_QUEUE_FAMILY_IGNORED, VK_QUEUE_FAMILY_IGNORED);
}

// ----------------------------------------------------------------
// Function:	FlushInitialUploads
// Description:	Record initial upload commands for the transfer queue
// ----------------------------------------------------------------
void FGpuTexture_Vulkan::FlushInitialUploads(VkCommandBuffer CommandBuffer, FArray<FGpuStagingRelease_Vulkan>& rStagingReleases, uint32 SourceQueueFamily, uint32 DestinationQueueFamily)
{
	FlushUploads(CommandBuffer, &rStagingReleases, SourceQueueFamily, DestinationQueueFamily);
}

// ----------------------------------------------------------------
// Function:	FlushUploads
// Description:	Transition image, copy all staged data, then transition to shader read
// ----------------------------------------------------------------
void FGpuTexture_Vulkan::FlushUploads(VkCommandBuffer CommandBuffer, FArray<FGpuStagingRelease_Vulkan>* pStagingReleases, uint32 SourceQueueFamily, uint32 DestinationQueueFamily)
{
	if (m_nPendingUploads == 0)
		return;

	// Transition: UNDEFINED -> TRANSFER_DST_OPTIMAL
	{
		VkImageMemoryBarrier2 Barrier{};
		Barrier.sType = VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER_2;
		Barrier.srcQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
		Barrier.dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
		Barrier.srcStageMask = VK_PIPELINE_STAGE_2_NONE;
		Barrier.srcAccessMask = VK_ACCESS_2_NONE;
		Barrier.dstStageMask = VK_PIPELINE_STAGE_2_COPY_BIT;
		Barrier.dstAccessMask = VK_ACCESS_2_TRANSFER_WRITE_BIT;
		Barrier.oldLayout = VK_IMAGE_LAYOUT_UNDEFINED;
		Barrier.newLayout = VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL;
		Barrier.image = m_Image;
		Barrier.subresourceRange.aspectMask = GetAspectFlags();
		Barrier.subresourceRange.baseMipLevel = 0;
		Barrier.subresourceRange.levelCount = VK_REMAINING_MIP_LEVELS;
		Barrier.subresourceRange.baseArrayLayer = 0;
		Barrier.subresourceRange.layerCount = VK_REMAINING_ARRAY_LAYERS;

		VkDependencyInfo DependencyInfo{};
		DependencyInfo.sType = VK_STRUCTURE_TYPE_DEPENDENCY_INFO;
		DependencyInfo.imageMemoryBarrierCount = 1;
		DependencyInfo.pImageMemoryBarriers = &Barrier;

		vkCmdPipelineBarrier2(CommandBuffer, &DependencyInfo);
	}

	// Copy each staged upload
	for (int iUpload = 0; iUpload < m_nPendingUploads; iUpload++)
	{
		LPendingUpload& rUpload = m_aPendingUploads[iUpload];
		F_ASSERT(rUpload.m_StagingBuffer != VK_NULL_HANDLE);

		VkBufferImageCopy CopyRegion{};
		CopyRegion.bufferOffset = 0;
		CopyRegion.imageSubresource.aspectMask = GetAspectFlags();
		CopyRegion.imageSubresource.mipLevel = rUpload.m_MipLevel;
		CopyRegion.imageSubresource.baseArrayLayer = rUpload.m_LayerOrDepthSlice;
		CopyRegion.imageSubresource.layerCount = 1;
		CopyRegion.imageOffset = { 0, 0, 0 };
		CopyRegion.imageExtent = {
			uint32(GetMipWidth(rUpload.m_MipLevel)),
			uint32(GetMipHeight(rUpload.m_MipLevel)),
			uint32(rUpload.m_DepthSliceCount)
		};

		if (m_Type == F_GPU_TEXTURE_3D)
		{
			CopyRegion.imageSubresource.baseArrayLayer = 0;
			CopyRegion.imageSubresource.layerCount = 1;
			CopyRegion.imageOffset.z = 0;
		}

		vkCmdCopyBufferToImage(CommandBuffer, rUpload.m_StagingBuffer, m_Image, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, 1, &CopyRegion);
	}

	// Transition: TRANSFER_DST_OPTIMAL -> SHADER_READ_ONLY_OPTIMAL
	{
		const bool bQueueFamilyTransfer = pStagingReleases != nullptr && SourceQueueFamily != DestinationQueueFamily;
		VkImageMemoryBarrier2 Barrier{};
		Barrier.sType = VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER_2;
		Barrier.srcQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
		Barrier.dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
		Barrier.srcStageMask = VK_PIPELINE_STAGE_2_COPY_BIT;
		Barrier.srcAccessMask = VK_ACCESS_2_TRANSFER_WRITE_BIT;
		if (pStagingReleases != nullptr)
		{
			Barrier.dstStageMask = VK_PIPELINE_STAGE_2_NONE;
			Barrier.dstAccessMask = VK_ACCESS_2_NONE;
			if (bQueueFamilyTransfer)
			{
				Barrier.srcQueueFamilyIndex = SourceQueueFamily;
				Barrier.dstQueueFamilyIndex = DestinationQueueFamily;
			}
		}
		else
		{
			Barrier.dstStageMask = VK_PIPELINE_STAGE_2_FRAGMENT_SHADER_BIT | VK_PIPELINE_STAGE_2_VERTEX_SHADER_BIT | VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT;
			Barrier.dstAccessMask = VK_ACCESS_2_SHADER_READ_BIT;
		}
		Barrier.oldLayout = VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL;
		Barrier.newLayout = VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL;
		Barrier.image = m_Image;
		Barrier.subresourceRange.aspectMask = GetAspectFlags();
		Barrier.subresourceRange.baseMipLevel = 0;
		Barrier.subresourceRange.levelCount = VK_REMAINING_MIP_LEVELS;
		Barrier.subresourceRange.baseArrayLayer = 0;
		Barrier.subresourceRange.layerCount = VK_REMAINING_ARRAY_LAYERS;

		VkDependencyInfo DependencyInfo{};
		DependencyInfo.sType = VK_STRUCTURE_TYPE_DEPENDENCY_INFO;
		DependencyInfo.imageMemoryBarrierCount = 1;
		DependencyInfo.pImageMemoryBarriers = &Barrier;

		vkCmdPipelineBarrier2(CommandBuffer, &DependencyInfo);
	}

	m_CurrentLayout = VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL;

	// Defer staging buffer release until the GPU is done with the copy commands
	for (int iUpload = 0; iUpload < m_nPendingUploads; iUpload++)
	{
		LPendingUpload& rUpload = m_aPendingUploads[iUpload];
		if (pStagingReleases != nullptr)
			pStagingReleases->PushBack({ rUpload.m_StagingBuffer, rUpload.m_StagingAllocation });
		else
			m_pContext->EnqueueStagingRelease(rUpload.m_StagingBuffer, rUpload.m_StagingAllocation);

		rUpload.m_StagingBuffer = VK_NULL_HANDLE;
	}

	m_nPendingUploads = 0;
}
