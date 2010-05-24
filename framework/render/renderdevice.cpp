// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// File: renderdevice.cpp
//
// Copyright (C) Markus Buretorp
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

#include "renderdevice.h"

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	CRenderAttrib
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
CRenderAttrib::CRenderAttrib()
{
	m_ZTest = RD_TEST_LESS;
	m_CullMode = RD_CULLMODE_BACKFACE;
	m_BlendMode = RD_BLENDMODE_REPLACE;
	m_RasterMode = RD_RASTERMODE_FILL;
	m_DepthOffset = 0;
	m_Shader = 0;
	m_ClipRect = 0;
	m_StencilMask = 0xFF;
	m_StencilOpBack = 0;
	m_StencilOpFront = 0;
	m_StencilTestBack = 0;
	m_StencilTestFront = 0;
	m_bWriteZ = true;
	m_bWriteColor = true;
	m_bStencil = false;
	m_VertexStride = 0;

	FMemZero(m_Uniforms, sizeof(m_Uniforms));
	FMemZero(m_Textures, sizeof(m_Textures));
	FMemZero(m_TexturesOld, sizeof(m_TexturesOld));
	FMemZero(m_VertexAttribs, sizeof(m_VertexAttribs));

#ifdef F_CONF_DEBUG
	m_pShaderName = "";
#endif
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	~CRenderAttrib
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
CRenderAttrib::~CRenderAttrib()
{
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	SetStencilTest
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void CRenderAttrib::SetStencilTest(ERenderDeviceTest Test, int Ref, int Mask)
{
	SetStencilTestBack(Test, Ref, Mask);
	SetStencilTestFront(Test, Ref, Mask);
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	SetStencilTestBack
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void CRenderAttrib::SetStencilTestBack(ERenderDeviceTest Test, int Ref, int Mask)
{
	m_StencilTestBack = (Test) | (Ref << 4) | (Mask << 12);
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	SetStencilTestFront
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void CRenderAttrib::SetStencilTestFront(ERenderDeviceTest Test, int Ref, int Mask)
{
	m_StencilTestFront = (Test) | (Ref << 4) | (Mask << 12);
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	SetStencilOp
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void CRenderAttrib::SetStencilOp(ERenderDeviceStencilOp StencilFail, ERenderDeviceStencilOp ZFail, ERenderDeviceStencilOp ZPass)
{
	SetStencilOpBack(StencilFail, ZFail, ZPass);
	SetStencilOpFront(StencilFail, ZFail, ZPass);
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	SetStencilOpBack
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void CRenderAttrib::SetStencilOpBack(ERenderDeviceStencilOp StencilFail, ERenderDeviceStencilOp ZFail, ERenderDeviceStencilOp ZPass)
{
	m_StencilOpBack = (StencilFail) | (ZFail << 4) | (ZPass << 8);
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	SetStencilOpFront
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void CRenderAttrib::SetStencilOpFront(ERenderDeviceStencilOp StencilFail, ERenderDeviceStencilOp ZFail, ERenderDeviceStencilOp ZPass)
{
	m_StencilOpFront = (StencilFail) | (ZFail << 4) | (ZPass << 8);
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	SetShader
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void CRenderAttrib::SetShader(uint32 Hash, uint32 Variation)
{
	m_Shader = Hash;
	m_ShaderVariation = Variation;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	SetShader
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void CRenderAttrib::SetShader(const char *pName, uint32 Variation)
{
	SetShader(FHash32(pName), Variation);

#ifdef F_CONF_DEBUG
	m_pShaderName = pName;
#endif
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	SetUniformBuffer
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void CRenderAttrib::SetUniformBuffer(int iIndex, CUniformBuffer *pUB)
{
	F_ASSERT2(iIndex >= 0 && iIndex < RD_MAX_UNIFORMBINDINGS, "Index out of range");
	m_Uniforms[iIndex] = pUB;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	SetVertexStride
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void CRenderAttrib::SetVertexStride(int Stride)
{
	F_ASSERT2(Stride < (1<<12), "Vertex stride to large");
	m_VertexStride = Stride;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	SetVertexAttrib
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void CRenderAttrib::SetVertexAttrib(ERenderDeviceVertexAttrib iAttrib, int ByteOffset, int nComp, ERenderDeviceDataType Type)
{
	F_ASSERT2(ByteOffset < (1<<24), "Byte offset to large");

	uint32 Attrib = 0;
	Attrib |= uint32(ByteOffset);
	Attrib |= uint32(nComp) << 24;
	Attrib |= uint32(Type) << 28;

	m_VertexAttribs[iAttrib] = Attrib;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	SetTexture
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void CRenderAttrib::SetTexture(int iBinding, FTexture *pTexture)
{
	F_ASSERT(iBinding >= 0 && iBinding < RD_MAX_TEXTUREBINDINGS);
	m_Textures[iBinding] = pTexture;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	SetTextureOld
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void CRenderAttrib::SetTextureOld(int iSlot, CTexture *pTexture)
{
	F_ASSERT(iSlot >= 0 && iSlot < RD_MAX_TEXTUREBINDINGS);
	m_TexturesOld[iSlot] = pTexture;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	SetClipRect
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void CRenderAttrib::SetClipRect(const ivec2 &Min, const ivec2 &Max)
{
	F_ASSERT(Min.x <= Max.x && Min.y <= Max.y);

	m_ClipRect |= Max.y;
	m_ClipRect <<= 12;
	m_ClipRect |= Max.x;
	m_ClipRect <<= 12;
	m_ClipRect |= Min.y;
	m_ClipRect <<= 12;
	m_ClipRect |= Min.x;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	ClearClipRect
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void CRenderAttrib::ClearClipRect()
{
	m_ClipRect = 0;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	ClearTextures
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void CRenderAttrib::ClearTextures()
{
	for (int i = RD_MAX_TEXTUREBINDINGS; i--;)
		m_TexturesOld[i] = 0;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	ClearVertexAttribs
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void CRenderAttrib::ClearVertexAttribs()
{
	for (int i = RD_MAX_VERTEXATTRIB; i--;)
		m_VertexAttribs[i] = 0;
}
