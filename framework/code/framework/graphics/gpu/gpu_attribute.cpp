// ----------------------------------------------------------------
// File: gpu_attribute.cpp
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#include "gpu_attribute.h"
#include "gpu_texture.h"

// ----------------------------------------------------------------
// Function:	ClearTextures
// Description:	N/A
// ----------------------------------------------------------------
void FGpuBaseAttrib::ClearTextures()
{
	for (int i = F_GPU_MAX_TEXTURE_BINDINGS; i--;)
	{
		m_pTextures[i] = nullptr;
		m_pSamplers[i] = nullptr;
	}
}

// ----------------------------------------------------------------
// Function:	SetDefault
// Description:	N/A
// ----------------------------------------------------------------
void FGpuBaseAttrib::SetDefault()
{
	m_Shader = FStringHash();
	m_ShaderCombination = 0;

	FMemory::Zero(m_pTextures, sizeof(m_pTextures));
	FMemory::Zero(m_pSamplers, sizeof(m_pSamplers));
	FMemory::Zero(m_pStorageBuffers, sizeof(m_pStorageBuffers));
	FMemory::Zero(m_ShaderConstants, sizeof(m_ShaderConstants));
}

// ----------------------------------------------------------------
// Function:	SetShader
// Description:	N/A
// ----------------------------------------------------------------
void FGpuBaseAttrib::SetShader(const FStringHash& Name, uint32 Combination)
{
	m_Shader = Name;
	m_ShaderCombination = uint8(Combination);
}

// ----------------------------------------------------------------
// Function:	SetShaderConstants
// Description:	N/A
// ----------------------------------------------------------------
void FGpuBaseAttrib::SetShaderConstants(int iBinding, const void* pData, uint32 Size)
{
	F_ASSERT_MSG(iBinding >= 0 && iBinding < F_GPU_MAX_CONSTANT_BINDINGS, "Index out of range");
	m_ShaderConstants[iBinding].m_pData = pData;
	m_ShaderConstants[iBinding].m_Size = Size;
}

// ----------------------------------------------------------------
// Function:	SetTexture
// Description:	N/A
// ----------------------------------------------------------------
void FGpuBaseAttrib::SetTexture(int iBinding, const FGpuTexture* pTexture, const FGpuSampler* pSampler)
{
	F_ASSERT(iBinding >= 0 && iBinding < F_GPU_MAX_TEXTURE_BINDINGS);
	m_pTextures[iBinding] = const_cast<FGpuTexture*>(pTexture);
	m_pSamplers[iBinding] = const_cast<FGpuSampler*>(pSampler);
}

// ----------------------------------------------------------------
// Function:	SetTexture
// Description:	N/A
// ----------------------------------------------------------------
void FGpuBaseAttrib::SetTexture(int iBinding, const FGpuTexture* pTexture, FGpuBuiltinSampler Sampler)
{
	F_ASSERT(iBinding >= 0 && iBinding < F_GPU_MAX_TEXTURE_BINDINGS);
	m_pTextures[iBinding] = const_cast<FGpuTexture*>(pTexture);
	m_pSamplers[iBinding] = reinterpret_cast<FGpuSampler*>((uintptr(Sampler) << 1) | 1);
}

// ----------------------------------------------------------------
// Function:	SetStorageBuffer
// Description:	N/A
// ----------------------------------------------------------------
void FGpuBaseAttrib::SetStorageBuffer(int iBinding, FGpuBuffer* pBuffer)
{
	F_ASSERT(iBinding >= 0 && iBinding < F_GPU_MAX_STORAGE_BINDINGS);
	m_pStorageBuffers[iBinding] = pBuffer;
}

// ----------------------------------------------------------------
// Function:	ClearScissorRect
// Description:	N/A
// ----------------------------------------------------------------
void FGpuGraphicsAttrib::ClearScissorRect()
{
	m_ScissorRect = 0;
}

// ----------------------------------------------------------------
// Function:	SetDefault
// Description:	N/A
// ----------------------------------------------------------------
void FGpuGraphicsAttrib::SetDefault()
{
	FGpuBaseAttrib::SetDefault();
	m_ZTest = F_GPU_TEST_LESS;
	m_FaceCull = F_GPU_CULL_BACK;
	m_BlendMode = F_GPU_BLENDMODE_REPLACE;
	m_RasterMode = F_GPU_RASTERMODE_FILL;
	m_Flags = 0;
	m_DepthOffset = 0;
	m_ScissorRect = 0;
	m_StencilMask = 0xFF;
	m_StencilOpBack = 0;
	m_StencilOpFront = 0;
	m_StencilTestBack = 0;
	m_StencilTestFront = 0;
	m_bWriteZ = true;
	m_bWriteColor = true;
	m_bStencil = false;
	m_VertexAttribUsageMask = 0xFF;
}

// ----------------------------------------------------------------
// Function:	SetStencilTest
// Description:	N/A
// ----------------------------------------------------------------
void FGpuGraphicsAttrib::SetStencilTest(FGpuTest Test, int Ref, int Mask)
{
	SetStencilTestBack(Test, Ref, Mask);
	SetStencilTestFront(Test, Ref, Mask);
}

// ----------------------------------------------------------------
// Function:	SetStencilTestBack
// Description:	N/A
// ----------------------------------------------------------------
void FGpuGraphicsAttrib::SetStencilTestBack(FGpuTest Test, int Ref, int Mask)
{
	m_StencilTestBack = (Test) | (Ref << 4) | (Mask << 12);
}

// ----------------------------------------------------------------
// Function:	SetStencilTestFront
// Description:	N/A
// ----------------------------------------------------------------
void FGpuGraphicsAttrib::SetStencilTestFront(FGpuTest Test, int Ref, int Mask)
{
	m_StencilTestFront = (Test) | (Ref << 4) | (Mask << 12);
}

// ----------------------------------------------------------------
// Function:	SetStencilOp
// Description:	N/A
// ----------------------------------------------------------------
void FGpuGraphicsAttrib::SetStencilOp(FGpuStencilOperation StencilFail, FGpuStencilOperation ZFail, FGpuStencilOperation ZPass)
{
	SetStencilOpBack(StencilFail, ZFail, ZPass);
	SetStencilOpFront(StencilFail, ZFail, ZPass);
}

// ----------------------------------------------------------------
// Function:	SetStencilOpBack
// Description:	N/A
// ----------------------------------------------------------------
void FGpuGraphicsAttrib::SetStencilOpBack(FGpuStencilOperation StencilFail, FGpuStencilOperation ZFail, FGpuStencilOperation ZPass)
{
	m_StencilOpBack = (StencilFail) | (ZFail << 4) | (ZPass << 8);
}

// ----------------------------------------------------------------
// Function:	SetStencilOpFront
// Description:	N/A
// ----------------------------------------------------------------
void FGpuGraphicsAttrib::SetStencilOpFront(FGpuStencilOperation StencilFail, FGpuStencilOperation ZFail, FGpuStencilOperation ZPass)
{
	m_StencilOpFront = (StencilFail) | (ZFail << 4) | (ZPass << 8);
}

// ----------------------------------------------------------------
// Function:	SetScissorRect
// Description:	N/A
// ----------------------------------------------------------------
void FGpuGraphicsAttrib::SetScissorRect(const ivec2& Min, const ivec2& Max)
{
	F_ASSERT(Min.x >= 0 && Min.y >= 0 && Max.x <= 0x3FFF && Max.y <= 0x3FFF);
	F_ASSERT(Min.x <= Max.x && Min.y <= Max.y);

	m_ScissorRect = uint64(Min.x) | (uint64(Min.y) << 14) | (uint64(Max.x) << 28) | (uint64(Max.y) << 42);
}

// ----------------------------------------------------------------
// Function:	SetDefault
// Description:	N/A
// ----------------------------------------------------------------
void FGpuComputeAttrib::SetDefault()
{
	FGpuBaseAttrib::SetDefault();
	FMemory::Zero(m_pStorageBuffersRW, sizeof(m_pStorageBuffersRW));
	FMemory::Zero(m_pStorageTexturesRW, sizeof(m_pStorageTexturesRW));
	FMemory::Zero(m_aStorageTextureRWMipLevels, sizeof(m_aStorageTextureRWMipLevels));
}

// ----------------------------------------------------------------
// Function:	SetStorageBufferRW
// Description:	N/A
// ----------------------------------------------------------------
void FGpuComputeAttrib::SetStorageBufferRW(int iBinding, FGpuBuffer* pBuffer)
{
	F_ASSERT(iBinding >= 0 && iBinding < F_GPU_MAX_STORAGE_BINDINGS);
	m_pStorageBuffersRW[iBinding] = pBuffer;
}

// ----------------------------------------------------------------
// Function:	SetStorageTextureRW
// Description:	N/A
// ----------------------------------------------------------------
void FGpuComputeAttrib::SetStorageTextureRW(int iBinding, FGpuTexture* pTexture, int MipLevel)
{
	F_ASSERT(iBinding >= 0 && iBinding < F_GPU_MAX_TEXTURE_BINDINGS);
	F_ASSERT(pTexture == nullptr || pTexture->GetType() == F_GPU_TEXTURE_2D);
	F_ASSERT(pTexture == nullptr || pTexture->IsStorageRW());
	F_ASSERT(pTexture == nullptr || MipLevel >= 0 && MipLevel < pTexture->GetNumMipLevels());
	m_pStorageTexturesRW[iBinding] = pTexture;
	m_aStorageTextureRWMipLevels[iBinding] = pTexture != nullptr ? uint8(MipLevel) : 0;
}
