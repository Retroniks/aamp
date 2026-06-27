// ----------------------------------------------------------------
// File: gpu_vulkan_sampler.cpp
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#include "gpu_vulkan_sampler.h"
#include "gpu_vulkan_context.h"
#include "gpu_vulkan_translation.h"

// ----------------------------------------------------------------
// Function:	FGpuSampler_Vulkan
// Description:	N/A
// ----------------------------------------------------------------
FGpuSampler_Vulkan::FGpuSampler_Vulkan(FGpuContext_Vulkan* pContext, const FGpuSamplerDesc& Desc)
	: m_Device(pContext->GetDevice())
{
	const bool bBilinear = Desc.m_Filter == F_GPU_TEXTURE_FILTER_BILINEAR || Desc.m_Filter == F_GPU_TEXTURE_FILTER_BILINEAR_MIPMAP;
	const bool bMipmap = (Desc.m_Filter & F_GPU_TEXTURE_BIT_MIPMAP) != 0;
	const bool bShadow = Desc.m_Filter == F_GPU_TEXTURE_FILTER_SHADOW;
	const bool bAnisotropy = Desc.m_MaxAnisotropy > 1.0f;
	const VkFilter Filter = (bBilinear || bShadow) ? VK_FILTER_LINEAR : VK_FILTER_NEAREST;
	const VkSamplerAddressMode AddressMode = Desc.m_Wrap == F_GPU_TEXTURE_WRAP_CLAMP ? VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_EDGE : VK_SAMPLER_ADDRESS_MODE_REPEAT;

	VkSamplerCreateInfo SamplerInfo{};
	SamplerInfo.sType = VK_STRUCTURE_TYPE_SAMPLER_CREATE_INFO;
	SamplerInfo.magFilter = Filter;
	SamplerInfo.minFilter = Filter;
	SamplerInfo.mipmapMode = bMipmap ? VK_SAMPLER_MIPMAP_MODE_LINEAR : VK_SAMPLER_MIPMAP_MODE_NEAREST;
	SamplerInfo.addressModeU = AddressMode;
	SamplerInfo.addressModeV = AddressMode;
	SamplerInfo.addressModeW = AddressMode;
	SamplerInfo.mipLodBias = Desc.m_MipLodBias;
	SamplerInfo.anisotropyEnable = bAnisotropy ? VK_TRUE : VK_FALSE;
	SamplerInfo.maxAnisotropy = bAnisotropy ? Desc.m_MaxAnisotropy : 1.0f;
	SamplerInfo.compareEnable = bShadow ? VK_TRUE : VK_FALSE;
	SamplerInfo.compareOp = bShadow ? FGpuTranslation_Vulkan::ToCompareOp(Desc.m_CompareOp) : VK_COMPARE_OP_ALWAYS;
	SamplerInfo.minLod = Desc.m_MinLod;
	SamplerInfo.maxLod = Desc.m_MaxLod;
	SamplerInfo.borderColor = VK_BORDER_COLOR_FLOAT_OPAQUE_WHITE;

	if (vkCreateSampler(m_Device, &SamplerInfo, nullptr, &m_Sampler) != VK_SUCCESS)
		FLog::Error("[VulkanDrv] vkCreateSampler failed");
}

// ----------------------------------------------------------------
// Function:	~FGpuSampler_Vulkan
// Description:	N/A
// ----------------------------------------------------------------
FGpuSampler_Vulkan::~FGpuSampler_Vulkan()
{
	if (m_Sampler != VK_NULL_HANDLE)
	{
		vkDestroySampler(m_Device, m_Sampler, nullptr);
		m_Sampler = VK_NULL_HANDLE;
	}
}
