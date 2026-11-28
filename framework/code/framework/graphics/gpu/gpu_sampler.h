// ----------------------------------------------------------------
// File: gpu_sampler.h
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#pragma once

#include "gpu_resource.h"
#include "gpu_types.h"

// ----------------------------------------------------------------
// Struct:		FGpuSamplerDesc
// Description:	Descriptor for creating a GPU sampler object
// ----------------------------------------------------------------
struct FGpuSamplerDesc
{
	// Texture filtering mode
	FGpuTextureFilter m_Filter = F_GPU_TEXTURE_FILTER_NEAREST;
	// Texture coordinate wrapping mode
	FGpuTextureWrap m_Wrap = F_GPU_TEXTURE_WRAP_REPEAT;
	// Maximum anisotropy samples, 0 = disabled
	float32 m_MaxAnisotropy = 0.0f;
	// Minimum mipmap LOD clamp
	float32 m_MinLod = 0.0f;
	// Maximum mipmap LOD clamp
	float32 m_MaxLod = 1000.0f;
	// Mipmap LOD bias
	float32 m_MipLodBias = 0.0f;
	// Compare function used when filter is F_GPU_TEXTURE_FILTER_SHADOW
	FGpuTest m_CompareOp = F_GPU_TEST_LESS_EQUAL;
};

// ----------------------------------------------------------------
// Class:		FGpuSampler
// Description:	Texture sampling state object
// ----------------------------------------------------------------
class FGpuSampler : public FGpuNativeResource
{
protected:
	FGpuSampler() = default;
};
