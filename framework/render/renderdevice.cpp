// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// File: renderdevice.cpp
//
// Copyright (C) Markus Buretorp
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

#include "renderdevice.h"

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	FRenderAttrib
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
FRenderAttrib::FRenderAttrib()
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
	FMemZero(m_VertexAttribs, sizeof(m_VertexAttribs));
	FMemZero(m_ParameterBuffers, sizeof(m_ParameterBuffers));

#ifdef F_CONF_DEBUG
	m_pShaderName = "";
#endif
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	~FRenderAttrib
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
FRenderAttrib::~FRenderAttrib()
{
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	SetStencilTest
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void FRenderAttrib::SetStencilTest(ERenderDeviceTest Test, int Ref, int Mask)
{
	SetStencilTestBack(Test, Ref, Mask);
	SetStencilTestFront(Test, Ref, Mask);
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	SetStencilTestBack
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void FRenderAttrib::SetStencilTestBack(ERenderDeviceTest Test, int Ref, int Mask)
{
	m_StencilTestBack = (Test) | (Ref << 4) | (Mask << 12);
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	SetStencilTestFront
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void FRenderAttrib::SetStencilTestFront(ERenderDeviceTest Test, int Ref, int Mask)
{
	m_StencilTestFront = (Test) | (Ref << 4) | (Mask << 12);
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	SetStencilOp
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void FRenderAttrib::SetStencilOp(ERenderDeviceStencilOp StencilFail, ERenderDeviceStencilOp ZFail, ERenderDeviceStencilOp ZPass)
{
	SetStencilOpBack(StencilFail, ZFail, ZPass);
	SetStencilOpFront(StencilFail, ZFail, ZPass);
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	SetStencilOpBack
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void FRenderAttrib::SetStencilOpBack(ERenderDeviceStencilOp StencilFail, ERenderDeviceStencilOp ZFail, ERenderDeviceStencilOp ZPass)
{
	m_StencilOpBack = (StencilFail) | (ZFail << 4) | (ZPass << 8);
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	SetStencilOpFront
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void FRenderAttrib::SetStencilOpFront(ERenderDeviceStencilOp StencilFail, ERenderDeviceStencilOp ZFail, ERenderDeviceStencilOp ZPass)
{
	m_StencilOpFront = (StencilFail) | (ZFail << 4) | (ZPass << 8);
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	SetShader
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void FRenderAttrib::SetShader(uint32 Hash, uint32 Variation)
{
	m_Shader = Hash;
	m_ShaderVariation = Variation;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	SetShader
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void FRenderAttrib::SetShader(const char *pName, uint32 Variation)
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
void FRenderAttrib::SetUniformBuffer(int iIndex, CUniformBuffer *pUB)
{
	F_ASSERT2(iIndex >= 0 && iIndex < RD_MAX_PARAMETERBINDINGS, "Index out of range");
	m_Uniforms[iIndex] = pUB;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	SetShaderParameters
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void FRenderAttrib::SetShaderParameters(int iBinding, FRenderBuffer* pBuffer)
{
	F_ASSERT(pBuffer->m_Type == RD_BUFFER_PARAMETER);
	F_ASSERT2(iBinding >= 0 && iBinding < RD_MAX_PARAMETERBINDINGS, "Index out of range");
	m_ParameterBuffers[iBinding] = pBuffer;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	SetVertexStride
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void FRenderAttrib::SetVertexStride(int Stride)
{
	F_ASSERT2(Stride < (1<<12), "Vertex stride to large");
	m_VertexStride = Stride;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	SetVertexAttrib
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void FRenderAttrib::SetVertexAttrib(ERenderDeviceVertexAttrib iAttrib, int ByteOffset, int nComp, ERenderDeviceDataType Type)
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
void FRenderAttrib::SetTexture(int iBinding, FTexture *pTexture)
{
	F_ASSERT(iBinding >= 0 && iBinding < RD_MAX_TEXTUREBINDINGS);
	m_Textures[iBinding] = pTexture;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	SetClipRect
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void FRenderAttrib::SetClipRect(const ivec2 &Min, const ivec2 &Max)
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
void FRenderAttrib::ClearClipRect()
{
	m_ClipRect = 0;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	ClearTextures
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void FRenderAttrib::ClearTextures()
{
	for (int i = RD_MAX_TEXTUREBINDINGS; i--;)
		m_Textures[i] = 0;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	ClearVertexAttribs
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void FRenderAttrib::ClearVertexAttribs()
{
	for (int i = RD_MAX_VERTEXATTRIB; i--;)
		m_VertexAttribs[i] = 0;
}

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	GetFormatBytesPerPixel
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
int FRenderDevice::GetFormatBytesPerPixel(ERenderDeviceTexFormat Fmt)
{
	switch (Fmt)
	{
		case RD_FMT_R8:			return 1;
		case RD_FMT_RGB8:		return 3;
		case RD_FMT_RGBA8:		return 4;
		case RD_FMT_RGB10_A2:	return 4;
		case RD_FMT_SRGB8:		return 3;
		case RD_FMT_SRGB8_A8:	return 4;
		case RD_FMT_R16F:		return 2;
		case RD_FMT_R32F:		return 4;
		case RD_FMT_RGBA16F:	return 4*2;
		case RD_FMT_RGBA32F:	return 4*4;
	}

	F_BREAKPOINT;
	return 0;
}
