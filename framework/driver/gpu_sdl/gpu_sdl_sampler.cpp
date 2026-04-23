// ----------------------------------------------------------------
// File: gpu_sdl_sampler.cpp
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#include "gpu_sdl_context.h"
#include "gpu_sdl_sampler.h"
#include "gpu_sdl_translation.h"

// ----------------------------------------------------------------
// Function:	FGpuSampler_SDL
// Description:	N/A
// ----------------------------------------------------------------
FGpuSampler_SDL::FGpuSampler_SDL(FGpuContext_SDL* pContext, const FGpuSamplerDesc& Desc) : m_pSDLDevice(pContext->GetSDLDevice())
{
	const bool bBilinear = Desc.m_Filter == F_GPU_TEXTURE_FILTER_BILINEAR || Desc.m_Filter == F_GPU_TEXTURE_FILTER_BILINEAR_MIPMAP;
	const bool bMipmap = (Desc.m_Filter & F_GPU_TEXTURE_BIT_MIPMAP) != 0;
	const bool bShadow = Desc.m_Filter == F_GPU_TEXTURE_FILTER_SHADOW;
	const bool bAnisotropy = Desc.m_MaxAnisotropy > 1.0f;

	SDL_GPUSamplerCreateInfo SamplerInfo{};
	SamplerInfo.min_filter = (bBilinear || bShadow) ? SDL_GPU_FILTER_LINEAR : SDL_GPU_FILTER_NEAREST;
	SamplerInfo.mag_filter = (bBilinear || bShadow) ? SDL_GPU_FILTER_LINEAR : SDL_GPU_FILTER_NEAREST;
	SamplerInfo.mipmap_mode = bMipmap ? SDL_GPU_SAMPLERMIPMAPMODE_LINEAR : SDL_GPU_SAMPLERMIPMAPMODE_NEAREST;
	SamplerInfo.address_mode_u = FGpuTranslation_SDL::ToSamplerAddressMode(Desc.m_Wrap);
	SamplerInfo.address_mode_v = FGpuTranslation_SDL::ToSamplerAddressMode(Desc.m_Wrap);
	SamplerInfo.address_mode_w = FGpuTranslation_SDL::ToSamplerAddressMode(Desc.m_Wrap);
	SamplerInfo.mip_lod_bias = Desc.m_MipLodBias;
	SamplerInfo.min_lod = Desc.m_MinLod;
	SamplerInfo.max_lod = Desc.m_MaxLod;
	SamplerInfo.enable_anisotropy = bAnisotropy;
	SamplerInfo.max_anisotropy = bAnisotropy ? Desc.m_MaxAnisotropy : 0.0f;
	SamplerInfo.enable_compare = bShadow;
	SamplerInfo.compare_op = bShadow ? FGpuTranslation_SDL::ToCompareOp(Desc.m_CompareOp) : SDL_GPU_COMPAREOP_INVALID;

	m_pSDLSampler = SDL_CreateGPUSampler(m_pSDLDevice, &SamplerInfo);
}

// ----------------------------------------------------------------
// Function:	~FGpuSampler_SDL
// Description:	N/A
// ----------------------------------------------------------------
FGpuSampler_SDL::~FGpuSampler_SDL()
{
	if (m_pSDLSampler)
		SDL_ReleaseGPUSampler(m_pSDLDevice, m_pSDLSampler);
}
