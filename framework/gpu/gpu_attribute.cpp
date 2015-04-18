// ----------------------------------------------------------------
// File: gpu_attribute.cpp
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#include "gpu_attribute.h"
#include "gpu_buffer.h"

// ----------------------------------------------------------------
// Function:	FRenderAttrib
// Description: N/A
// ----------------------------------------------------------------
FRenderAttrib::FRenderAttrib()
{
	SetDefault();
}

// ----------------------------------------------------------------
// Function:	~FRenderAttrib
// Description: N/A
// ----------------------------------------------------------------
FRenderAttrib::~FRenderAttrib()
{
}

// ----------------------------------------------------------------
// Function:	SetDefault
// Description: N/A
// ----------------------------------------------------------------
void FRenderAttrib::SetDefault()
{
	m_ZTest = F_RENDER_TEST_LESS;
	m_FaceCull = F_RENDER_FACECULL_BACKFACE;
	m_BlendMode = F_RENDER_BLENDMODE_REPLACE;
	m_RasterMode = F_RENDER_RASTERMODE_FILL;
	m_Flags = 0;
	m_Program = 0;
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
void FRenderAttrib::SetStencilTest(FRenderTest Test, int Ref, int Mask)
{
	SetStencilTestBack(Test, Ref, Mask);
	SetStencilTestFront(Test, Ref, Mask);
}

// ----------------------------------------------------------------
// Function:	SetStencilTestBack
// Description: N/A
// ----------------------------------------------------------------
void FRenderAttrib::SetStencilTestBack(FRenderTest Test, int Ref, int Mask)
{
	m_StencilTestBack = (Test) | (Ref << 4) | (Mask << 12);
}

// ----------------------------------------------------------------
// Function:	SetStencilTestFront
// Description: N/A
// ----------------------------------------------------------------
void FRenderAttrib::SetStencilTestFront(FRenderTest Test, int Ref, int Mask)
{
	m_StencilTestFront = (Test) | (Ref << 4) | (Mask << 12);
}

// ----------------------------------------------------------------
// Function:	SetStencilOp
// Description: N/A
// ----------------------------------------------------------------
void FRenderAttrib::SetStencilOp(FRenderStencilOp StencilFail, FRenderStencilOp ZFail, FRenderStencilOp ZPass)
{
	SetStencilOpBack(StencilFail, ZFail, ZPass);
	SetStencilOpFront(StencilFail, ZFail, ZPass);
}

// ----------------------------------------------------------------
// Function:	SetStencilOpBack
// Description: N/A
// ----------------------------------------------------------------
void FRenderAttrib::SetStencilOpBack(FRenderStencilOp StencilFail, FRenderStencilOp ZFail, FRenderStencilOp ZPass)
{
	m_StencilOpBack = (StencilFail) | (ZFail << 4) | (ZPass << 8);
}

// ----------------------------------------------------------------
// Function:	SetStencilOpFront
// Description: N/A
// ----------------------------------------------------------------
void FRenderAttrib::SetStencilOpFront(FRenderStencilOp StencilFail, FRenderStencilOp ZFail, FRenderStencilOp ZPass)
{
	m_StencilOpFront = (StencilFail) | (ZFail << 4) | (ZPass << 8);
}

// ----------------------------------------------------------------
// Function:	SetProgram
// Description: N/A
// ----------------------------------------------------------------
void FRenderAttrib::SetProgram(const FStringHash& Name, uint32 Variation)
{
	m_Program = Name;
	m_ProgramVariation = Variation;
}

// ----------------------------------------------------------------
// Function:	SetProgramConstants
// Description: N/A
// ----------------------------------------------------------------
void FRenderAttrib::SetProgramConstants(int iBinding, FRenderBuffer* pBuffer)
{
	F_ASSERT(pBuffer->m_Type == F_RENDER_BUFFER_CONSTANT);
	F_ASSERT2(iBinding >= 0 && iBinding < F_RENDER_MAX_CONSTANTBINDINGS, "Index out of range");
	m_pProgramConstants[iBinding] = pBuffer;
}

// ----------------------------------------------------------------
// Function:	SetTexture
// Description: N/A
// ----------------------------------------------------------------
void FRenderAttrib::SetTexture(int iBinding, const FTexture* pTexture)
{
	F_ASSERT(iBinding >= 0 && iBinding < F_RENDER_MAX_TEXTUREBINDINGS);
	m_pTextures[iBinding] = const_cast<FTexture*>(pTexture);
}

// ----------------------------------------------------------------
// Function:	SetScissorRect
// Description: N/A
// ----------------------------------------------------------------
void FRenderAttrib::SetScissorRect(const ivec2& Min, const ivec2& Max)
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
void FRenderAttrib::ClearClipRect()
{
	m_ScissorRect = 0;
}

// ----------------------------------------------------------------
// Function:	ClearTextures
// Description: N/A
// ----------------------------------------------------------------
void FRenderAttrib::ClearTextures()
{
	for (int i = F_RENDER_MAX_TEXTUREBINDINGS; i--;)
		m_pTextures[i] = 0;
}
