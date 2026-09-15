// ----------------------------------------------------------------
// File: gpu_vulkan_pipeline.h
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#pragma once

#include <vulkan/vulkan.h>
#include <framework/base/container/flatmap.h>
#include <framework/graphics/gpu/gpu_pipeline.h>
#include <framework/graphics/gpu/gpu_shader.h>
#include "gpu_vulkan_shaderregistry.h"

class FGpuContext_Vulkan;

// ----------------------------------------------------------------
// Class:		FGpuPipelineCache_Vulkan
// Description:	Graphics and compute pipeline cache with shared descriptor set layouts
// ----------------------------------------------------------------
class FGpuPipelineCache_Vulkan
{
public:
	FGpuPipelineCache_Vulkan() = default;
	~FGpuPipelineCache_Vulkan();

	// Create pipeline cache and all shared descriptor set layouts and pipeline layouts
	void Create(VkDevice Device, VkPhysicalDevice PhysicalDevice);
	// Destroy all pipelines and layouts
	void Destroy();
	// Release the cached pipelines but keep the layouts and device, so pipelines can be rebuilt afterwards
	void ClearPipelines();

	// Get or create a graphics pipeline matching the specified render state and target formats
	VkPipeline GetOrCreate(const FGpuGraphicsAttrib* pAttrib, const FGpuGeometry* pGeometry, const FGpuShader_Vulkan* pShader, const VkFormat* pColorFormats, int nColorFormats, VkFormat DepthFormat);
	// Get or create a graphics pipeline from a descriptor (used for precompilation)
	VkPipeline GetOrCreate(const FGpuPipelineDesc& Desc, const FGpuShader_Vulkan* pShader);

	// Merge a payload written by ExportData into the Vulkan pipeline cache, returns false when it is not ours to use
	bool ImportData(const FArray<uint8>& Data);
	// Write out the Vulkan pipeline cache behind an identity record, so a later run can tell whether it can use it
	void ExportData(FArray<uint8>& rData) const;

	// Returns the driver pipeline cache, which makes building pipelines that share stages cheaper
	VkPipelineCache GetVulkanPipelineCache() const { return m_VulkanPipelineCache; }
	// Returns the graphics pipeline layout (5 descriptor sets)
	VkPipelineLayout GetGraphicsPipelineLayout() const { return m_GraphicsPipelineLayout; }
	// Returns the compute pipeline layout (5 descriptor sets)
	VkPipelineLayout GetComputePipelineLayout() const { return m_ComputePipelineLayout; }
	// Returns the sampler descriptor set layout
	VkDescriptorSetLayout GetSamplerSetLayout() const { return m_SamplerSetLayout; }
	// Returns the UBO descriptor set layout
	VkDescriptorSetLayout GetUBOSetLayout() const { return m_UBOSetLayout; }
	// Returns the storage buffer descriptor set layout
	VkDescriptorSetLayout GetStorageSetLayout() const { return m_StorageSetLayout; }
	// Returns the storage image descriptor set layout
	VkDescriptorSetLayout GetStorageImageSetLayout() const { return m_StorageImageSetLayout; }

private:
	VkPipeline BuildPipeline(const FGpuPipelineDesc& Desc, const FGpuShader_Vulkan* pShader);

private:
	FFlatMap<FGpuPipelineKey, VkPipeline> m_Pipelines;
	VkPipelineCache m_VulkanPipelineCache = VK_NULL_HANDLE;
	VkDevice m_Device = VK_NULL_HANDLE;
	VkPhysicalDevice m_PhysicalDevice = VK_NULL_HANDLE;
	VkDescriptorSetLayout m_SamplerSetLayout = VK_NULL_HANDLE;
	VkDescriptorSetLayout m_UBOSetLayout = VK_NULL_HANDLE;
	VkDescriptorSetLayout m_StorageSetLayout = VK_NULL_HANDLE;
	VkDescriptorSetLayout m_StorageImageSetLayout = VK_NULL_HANDLE;
	VkPipelineLayout m_GraphicsPipelineLayout = VK_NULL_HANDLE;
	VkPipelineLayout m_ComputePipelineLayout = VK_NULL_HANDLE;
};

// ----------------------------------------------------------------
// Class:		FGpuComputePipelineCache_Vulkan
// Description:	Compute pipeline cache
// ----------------------------------------------------------------
class FGpuComputePipelineCache_Vulkan
{
public:
	FGpuComputePipelineCache_Vulkan() = default;
	~FGpuComputePipelineCache_Vulkan();

	// Initialize with device and pipeline layout reference
	void Create(VkDevice Device, const FGpuPipelineCache_Vulkan* pPipelineCache);
	// Destroy all compute pipelines
	void Destroy();
	// Release the cached pipelines but keep the device, so pipelines can be rebuilt afterwards
	void ClearPipelines();

	// Get or create a compute pipeline for the specified shader
	VkPipeline GetOrCreate(uint32 NameHash, uint32 Combination, const FGpuShaderRegistry_Vulkan& Registry);

private:
	FFlatMap<uint64, VkPipeline> m_Pipelines;
	const FGpuPipelineCache_Vulkan* m_pPipelineCache = nullptr;
	VkDevice m_Device = VK_NULL_HANDLE;
};
