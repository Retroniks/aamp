// ----------------------------------------------------------------
// File: gpu_vulkan_texture.h
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#pragma once

#include <vulkan/vulkan.h>
#include <framework/base/container/array.h>
#include <framework/graphics/gpu/gpu_texture.h>
#include "gpu_vulkan_memory.h"

class FGpuContext_Vulkan;

// ----------------------------------------------------------------
// Class:		FGpuTexture_Vulkan
// Description:	Vulkan texture resource with image layout tracking
// ----------------------------------------------------------------
class FGpuTexture_Vulkan : public FGpuTexture
{
	static constexpr int MAX_PENDING_UPLOADS = F_GPU_MAX_MIP_LEVELS * FMax(int(F_GPU_CUBE_FACE_COUNT), F_GPU_MAX_ARRAY_LAYERS);

	struct LPendingUpload
	{
		VkBuffer m_StagingBuffer = VK_NULL_HANDLE;
		FGpuAllocation m_StagingAllocation;
		int m_MipLevel = 0;
		int m_LayerOrDepthSlice = 0;
		int m_DepthSliceCount = 1;
	};

public:
	FGpuTexture_Vulkan(FGpuContext_Vulkan* pContext, const FGpuTextureDesc& Desc);
	virtual ~FGpuTexture_Vulkan();

	// Enqueue for deletion
	virtual void Release() override final;

	// Stage pixel data for upload at the specified mip level and layer
	void StageUpload(const void* pData, int BytesPerPixel, int MipLevel, int LayerOrDepthSlice, int DepthSliceCount);
	// Issue all pending upload commands into CommandBuffer and release staging resources
	void FlushUploads(VkCommandBuffer CommandBuffer);
	// Issue initial upload commands and retain staging resources until the transfer submission completes
	void FlushInitialUploads(VkCommandBuffer CommandBuffer, FArray<FGpuStagingRelease_Vulkan>& rStagingReleases, uint32 SourceQueueFamily, uint32 DestinationQueueFamily);

	// Returns true if there are staged uploads waiting
	bool HasPendingUploads() const { return m_nPendingUploads > 0; }

	// Returns the Vulkan image handle
	VkImage GetImage() const { return m_Image; }
	// Returns the default image view
	VkImageView GetImageView() const { return m_ImageView; }
	// Returns the storage image view for a mip level
	VkImageView GetStorageImageView(int MipLevel) const { F_ASSERT(MipLevel >= 0 && MipLevel < GetNumMipLevels()); return m_aStorageImageViews[MipLevel]; }
	// Returns the Vulkan format
	VkFormat GetVulkanFormat() const { return m_VulkanFormat; }
	// Returns the current image layout
	VkImageLayout GetCurrentLayout() const { return m_CurrentLayout; }
	// Sets the tracked image layout
	void SetCurrentLayout(VkImageLayout Layout) { m_CurrentLayout = Layout; }
	// Returns the image aspect flags (color, depth, stencil)
	VkImageAspectFlags GetAspectFlags() const;
	// Returns true if all required native resources were created
	bool IsValid() const;

	// Resolve queued-resource indirection and return the underlying Vulkan resource
	static FGpuTexture_Vulkan* Get(FGpuTexture* pTexture);

private:
	// Shared upload path, staging is retained in pStagingReleases when it is not null
	void FlushUploads(VkCommandBuffer CommandBuffer, FArray<FGpuStagingRelease_Vulkan>* pStagingReleases, uint32 SourceQueueFamily, uint32 DestinationQueueFamily);

private:
	FGpuContext_Vulkan* m_pContext = nullptr;
	VkDevice m_Device = VK_NULL_HANDLE;
	VkImage m_Image = VK_NULL_HANDLE;
	VkImageView m_ImageView = VK_NULL_HANDLE;
	VkImageView m_aStorageImageViews[F_GPU_MAX_MIP_LEVELS]{};
	VkFormat m_VulkanFormat = VK_FORMAT_UNDEFINED;
	VkImageLayout m_CurrentLayout = VK_IMAGE_LAYOUT_UNDEFINED;
	FGpuAllocation m_Allocation;

	LPendingUpload m_aPendingUploads[MAX_PENDING_UPLOADS];
	int m_nPendingUploads = 0;
};
