// ----------------------------------------------------------------
// File: gpu_attribute.cpp
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#include "gpu_attribute.h"
#include "gpu_buffer.h"

// ----------------------------------------------------------------
// Function:	FGpuAttrib
// Description: N/A
// ----------------------------------------------------------------
FGpuAttrib::FGpuAttrib()
{
	SetDefault();
}

// ----------------------------------------------------------------
// Function:	~FGpuAttrib
// Description: N/A
// ----------------------------------------------------------------
FGpuAttrib::~FGpuAttrib()
{
}

// ----------------------------------------------------------------
// Function:	SetDefault
// Description: N/A
// ----------------------------------------------------------------
void FGpuAttrib::SetDefault()
{
	m_ZTest = F_GPU_TEST_LESS;
	m_FaceCull = F_GPU_CULL_BACK;
	m_BlendMode = F_GPU_BLENDMODE_REPLACE;
	m_RasterMode = F_GPU_RASTERMODE_FILL;
	m_Flags = 0;
	m_Program = FStringHash(0);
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

	FMemory::Zero(m_pTextures, sizeof(m_pTextures));
	FMemory::Zero(m_pProgramConstants, sizeof(m_pProgramConstants));
}

// ----------------------------------------------------------------
// Function:	SetStencilTest
// Description: N/A
// ----------------------------------------------------------------
void FGpuAttrib::SetStencilTest(FGpuTest Test, int Ref, int Mask)
{
	SetStencilTestBack(Test, Ref, Mask);
	SetStencilTestFront(Test, Ref, Mask);
}

// ----------------------------------------------------------------
// Function:	SetStencilTestBack
// Description: N/A
// ----------------------------------------------------------------
void FGpuAttrib::SetStencilTestBack(FGpuTest Test, int Ref, int Mask)
{
	m_StencilTestBack = (Test) | (Ref << 4) | (Mask << 12);
}

// ----------------------------------------------------------------
// Function:	SetStencilTestFront
// Description: N/A
// ----------------------------------------------------------------
void FGpuAttrib::SetStencilTestFront(FGpuTest Test, int Ref, int Mask)
{
	m_StencilTestFront = (Test) | (Ref << 4) | (Mask << 12);
}

// ----------------------------------------------------------------
// Function:	SetStencilOp
// Description: N/A
// ----------------------------------------------------------------
void FGpuAttrib::SetStencilOp(FGpuStencilOperation StencilFail, FGpuStencilOperation ZFail, FGpuStencilOperation ZPass)
{
	SetStencilOpBack(StencilFail, ZFail, ZPass);
	SetStencilOpFront(StencilFail, ZFail, ZPass);
}

// ----------------------------------------------------------------
// Function:	SetStencilOpBack
// Description: N/A
// ----------------------------------------------------------------
void FGpuAttrib::SetStencilOpBack(FGpuStencilOperation StencilFail, FGpuStencilOperation ZFail, FGpuStencilOperation ZPass)
{
	m_StencilOpBack = (StencilFail) | (ZFail << 4) | (ZPass << 8);
}

// ----------------------------------------------------------------
// Function:	SetStencilOpFront
// Description: N/A
// ----------------------------------------------------------------
void FGpuAttrib::SetStencilOpFront(FGpuStencilOperation StencilFail, FGpuStencilOperation ZFail, FGpuStencilOperation ZPass)
{
	m_StencilOpFront = (StencilFail) | (ZFail << 4) | (ZPass << 8);
}

// ----------------------------------------------------------------
// Function:	SetProgram
// Description: N/A
// ----------------------------------------------------------------
void FGpuAttrib::SetProgram(const FStringHash& Name, uint32 Combination)
{
	m_Program = Name;
	m_ProgramCombination = Combination;
}

// ----------------------------------------------------------------
// Function:	SetProgramConstants
// Description: N/A
// ----------------------------------------------------------------
void FGpuAttrib::SetProgramConstants(int iBinding, FGpuBuffer* pBuffer)
{
	F_ASSERT(pBuffer->m_Type == F_GPU_BUFFER_CONSTANT);
	F_ASSERT_MSG(iBinding >= 0 && iBinding < F_GPU_MAX_CONSTANTBINDINGS, "Index out of range");
	m_pProgramConstants[iBinding] = pBuffer;
}

// ----------------------------------------------------------------
// Function:	SetTexture
// Description: N/A
// ----------------------------------------------------------------
void FGpuAttrib::SetTexture(int iBinding, const FGpuTexture* pTexture)
{
	F_ASSERT(iBinding >= 0 && iBinding < F_GPU_MAX_TEXTUREBINDINGS);
	m_pTextures[iBinding] = const_cast<FGpuTexture*>(pTexture);
}

// ----------------------------------------------------------------
// Function:	SetScissorRect
// Description: N/A
// ----------------------------------------------------------------
void FGpuAttrib::SetScissorRect(const ivec2& Min, const ivec2& Max)
{
	F_ASSERT(Min.x <= Max.x && Min.y <= Max.y);

	m_ScissorRect |= Max.y;
	m_ScissorRect <<= 12;
	m_ScissorRect |= Max.x;
	m_ScissorRect <<= 12;
	m_ScissorRect |= Min.y;
	m_ScissorRect <<= 12;
	m_ScissorRect |= Min.x;
}

// ----------------------------------------------------------------
// Function:	ClearClipRect
// Description: N/A
// ----------------------------------------------------------------
void FGpuAttrib::ClearClipRect()
{
	m_ScissorRect = 0;
}

// ----------------------------------------------------------------
// Function:	ClearTextures
// Description: N/A
// ----------------------------------------------------------------
void FGpuAttrib::ClearTextures()
{
	for (int i = F_GPU_MAX_TEXTUREBINDINGS; i--;)
		m_pTextures[i] = 0;
}
