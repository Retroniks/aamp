// ----------------------------------------------------------------
// File: gpu_vulkan_sampler.h
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#pragma once

#include <vulkan/vulkan.h>
#include <framework/graphics/gpu/gpu_sampler.h>

class FGpuContext_Vulkan;

// ----------------------------------------------------------------
// Class:		FGpuSampler_Vulkan
// Description:	Vulkan sampler object
// ----------------------------------------------------------------
class FGpuSampler_Vulkan : public FGpuSampler
{
public:
	FGpuSampler_Vulkan(FGpuContext_Vulkan* pContext, const FGpuSamplerDesc& Desc);
	virtual ~FGpuSampler_Vulkan();

	// Returns the underlying Vulkan sampler handle
	VkSampler GetSampler() const { return m_Sampler; }

private:
	VkDevice m_Device = VK_NULL_HANDLE;
	VkSampler m_Sampler = VK_NULL_HANDLE;
};
