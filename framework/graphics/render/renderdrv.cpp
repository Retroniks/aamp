// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// File: renderdrv.cpp
//
// Copyright (C) Markus Buretorp
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

#include "renderdrv.h"

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	FRenderAttrib
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
FRenderAttrib::FRenderAttrib()
{
	SetDefault();
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	~FRenderAttrib
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
FRenderAttrib::~FRenderAttrib()
{
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	SetDefault
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void FRenderAttrib::SetDefault()
{
	m_ZTest = F_RENDER_TEST_LESS;
	m_FaceCull = F_RENDER_FACECULL_BACKFACE;
	m_BlendMode = F_RENDER_BLENDMODE_REPLACE;
	m_RasterMode = F_RENDER_RASTERMODE_FILL;
	m_DepthOffset = 0;
	m_Program = 0;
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

	FMemZero(m_pTextures, sizeof(m_pTextures));
	FMemZero(m_pProgramConstants, sizeof(m_pProgramConstants));

#ifdef F_CONFIG_DEBUG
	m_pShaderName = "";
#endif
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	SetStencilTest
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void FRenderAttrib::SetStencilTest(FRenderTest Test, int Ref, int Mask)
{
	SetStencilTestBack(Test, Ref, Mask);
	SetStencilTestFront(Test, Ref, Mask);
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	SetStencilTestBack
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void FRenderAttrib::SetStencilTestBack(FRenderTest Test, int Ref, int Mask)
{
	m_StencilTestBack = (Test) | (Ref << 4) | (Mask << 12);
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	SetStencilTestFront
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void FRenderAttrib::SetStencilTestFront(FRenderTest Test, int Ref, int Mask)
{
	m_StencilTestFront = (Test) | (Ref << 4) | (Mask << 12);
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	SetStencilOp
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void FRenderAttrib::SetStencilOp(FRenderDriverStencilOp StencilFail, FRenderDriverStencilOp ZFail, FRenderDriverStencilOp ZPass)
{
	SetStencilOpBack(StencilFail, ZFail, ZPass);
	SetStencilOpFront(StencilFail, ZFail, ZPass);
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	SetStencilOpBack
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void FRenderAttrib::SetStencilOpBack(FRenderDriverStencilOp StencilFail, FRenderDriverStencilOp ZFail, FRenderDriverStencilOp ZPass)
{
	m_StencilOpBack = (StencilFail) | (ZFail << 4) | (ZPass << 8);
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	SetStencilOpFront
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void FRenderAttrib::SetStencilOpFront(FRenderDriverStencilOp StencilFail, FRenderDriverStencilOp ZFail, FRenderDriverStencilOp ZPass)
{
	m_StencilOpFront = (StencilFail) | (ZFail << 4) | (ZPass << 8);
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	SetProgram
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void FRenderAttrib::SetProgram(uint32 Hash, uint32 Variation)
{
	m_Program = Hash;
	m_ProgramVariation = Variation;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	SetProgram
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void FRenderAttrib::SetProgram(const char* pName, uint32 Variation)
{
	SetProgram(FHash32(pName), Variation);

#ifdef F_CONFIG_DEBUG
	m_pShaderName = pName;
#endif
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	SetProgramConstants
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void FRenderAttrib::SetProgramConstants(int iBinding, FRenderBuffer* pBuffer)
{
	F_ASSERT(pBuffer->m_Type == F_RENDER_BUFFER_CONSTANT);
	F_ASSERT2(iBinding >= 0 && iBinding < F_RENDER_MAX_CONSTANTBINDINGS, "Index out of range");
	m_pProgramConstants[iBinding] = pBuffer;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	SetTexture
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void FRenderAttrib::SetTexture(int iBinding, FTexture* pTexture)
{
	F_ASSERT(iBinding >= 0 && iBinding < F_RENDER_MAX_TEXTUREBINDINGS);
	m_pTextures[iBinding] = pTexture;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	SetScissorRect
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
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

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	ClearClipRect
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void FRenderAttrib::ClearClipRect()
{
	m_ScissorRect = 0;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	ClearTextures
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void FRenderAttrib::ClearTextures()
{
	for (int i = F_RENDER_MAX_TEXTUREBINDINGS; i--;)
		m_pTextures[i] = 0;
}

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	GetFormatTexelSize
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
int FRenderDriver::GetFormatTexelSize(FRenderTextureFormat Fmt)
{
	switch (Fmt)
	{
		case F_RENDER_TEXTURE_FMT_R8:			return 1;
		case F_RENDER_TEXTURE_FMT_RGB8:		return 3;
		case F_RENDER_TEXTURE_FMT_RGBA8:		return 4;
		case F_RENDER_TEXTURE_FMT_RGB10_A2:	return 4;
		case F_RENDER_TEXTURE_FMT_SRGB8:		return 3;
		case F_RENDER_TEXTURE_FMT_SRGB8_A8:	return 4;
		case F_RENDER_TEXTURE_FMT_R16F:		return 2;
		case F_RENDER_TEXTURE_FMT_R32F:		return 4;
		case F_RENDER_TEXTURE_FMT_RGBA16F:	return 4*2;
		case F_RENDER_TEXTURE_FMT_RGBA32F:	return 4*4;
	}

	F_BREAKPOINT;
	return 0;
}
