// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// File: renderdevice_gl.cpp
//
// Copyright (C) Markus Buretorp
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

#include <sdk/glew/glew.h>
#include <sdk/glfw/include/GL/glfw.h>
#include <framework/base/libc.h>
#include <framework/math/mat4.h>
#include "renderdevice.h"
#include "rendertarget.h"
#include "vertexbuffer.h"
#include "shader.h"
#include "image.h"

using namespace NFramework;

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Name:		CRenderAttrib
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
NFramework::CRenderAttrib::CRenderAttrib()
{
	m_ZTest = RD_ZTEST_LESS;
	m_CullMode = RD_CULLMODE_BACKFACE;
	m_BlendMode = RD_BLENDMODE_REPLACE;
	m_RasterMode = RD_RASTERMODE_FILL;
	m_bWriteZ = true;
	m_bWriteColor = true;
	m_bStencil = false;
	m_pShader = 0x0;

	MemFill(m_Textures, 0, sizeof(m_Textures));
	MemFill(m_ShaderAttribs, 0, sizeof(m_ShaderAttribs));
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Name:		~CRenderAttrib
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
NFramework::CRenderAttrib::~CRenderAttrib()
{
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Name:		SetStencilTest
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void NFramework::CRenderAttrib::SetStencilTest(ERenderDeviceStencilTest Test, int Ref, int Mask)
{
	m_StencilTest = (Test) | (Test << 4) | (Ref << 8) | (Mask << 16);
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Name:		SetStencilTest
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void NFramework::CRenderAttrib::SetStencilTest(ERenderDeviceStencilTest FrontTest, ERenderDeviceStencilTest BackTest, int Ref, int Mask)
{
	m_StencilTest = (FrontTest) | (BackTest << 4) | (Ref << 8) | (Mask << 12);
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Name:		SetStencilOp
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void NFramework::CRenderAttrib::SetStencilOp(ERenderDeviceStencilOp StencilFail, ERenderDeviceStencilOp ZFail, ERenderDeviceStencilOp ZPass)
{
	m_StencilOpFront = m_StencilOpBack = (StencilFail) | (ZFail << 4) | (ZPass << 8);
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Name:		SetStencilOpBack
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void NFramework::CRenderAttrib::SetStencilOpBack(ERenderDeviceStencilOp StencilFail, ERenderDeviceStencilOp ZFail, ERenderDeviceStencilOp ZPass)
{
	m_StencilOpBack = (StencilFail) | (ZFail << 4) | (ZPass << 8);
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Name:		SetStencilOpFront
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void NFramework::CRenderAttrib::SetStencilOpFront(ERenderDeviceStencilOp StencilFail, ERenderDeviceStencilOp ZFail, ERenderDeviceStencilOp ZPass)
{
	m_StencilOpFront = (StencilFail) | (ZFail << 4) | (ZPass << 8);
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Name:		SetShader
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void NFramework::CRenderAttrib::SetShader(CShader *pShader)
{
	m_pShader = pShader;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Name:		SetShaderAttrib
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void NFramework::CRenderAttrib::SetShaderAttrib(int iAttrib, int ByteOffset, int Stride, int nComp, ERenderDeviceDataType Type)
{
	F_ASSERT(iAttrib >= 0 && iAttrib < RD_MAX_SHADERATTRIBS);
	uint64 rAttrib = m_ShaderAttribs[iAttrib];
	rAttrib |= uint64(ByteOffset);
	rAttrib |= uint64(Stride) << 32;
	rAttrib |= uint64(nComp) << 40;
	rAttrib |= uint64(Type) << 48;

	m_ShaderAttribs[iAttrib] = rAttrib;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Name:		SetTexture
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void NFramework::CRenderAttrib::SetTexture(int iSlot, CTexture *pTexture)
{
	F_ASSERT(iSlot >= 0 && iSlot < RD_MAX_TEXTURES);
	m_Textures[iSlot] = pTexture;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Name:		ClearTextures
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void NFramework::CRenderAttrib::ClearTextures()
{
	for (int i = RD_MAX_TEXTURES; i--;)
		m_Textures[i] = 0;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Name:		ClearShaderAttribs
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void NFramework::CRenderAttrib::ClearShaderAttribs()
{
	for (int i = RD_MAX_SHADERATTRIBS; i--;)
		m_ShaderAttribs[i] = 0;
}

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

CRenderDevice CRenderDevice::ms_PrimaryDeivce;

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Name:		CRenderDevice
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
NFramework::CRenderDevice::CRenderDevice()
{
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Name:		~CRenderDevice
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
NFramework::CRenderDevice::~CRenderDevice()
{
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Name:		Initialize
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
bool NFramework::CRenderDevice::Initialize(int Caps, int Flags, int Width, int Height, const char *pName)
{
	if (Caps & RD_CAPS_SHADERMODEL_4_0)
		return false;

	if (!glfwOpenWindow(Width, Height, 8, 8, 8, 8, 16, 8, (Flags & RD_FLAG_FULLSCREEN) ? GLFW_FULLSCREEN : GLFW_WINDOW))
		return false;

	m_Width = Width;
	m_Height = Height;

	glfwSetWindowTitle(pName);
//	glfwSetWindowSizeCallback(OnContextResize);
//	glfwSetWindowCloseCallback(OnContextDestroy);

	if (glewInit() != GLEW_OK)
		return false;

	RD_CHECKERRORS();

	// Check vendor
	const char *pDevice = (const char *)glGetString(GL_RENDERER);
	const char *pVendor = (const char *)glGetString(GL_VENDOR);

	if (StringFind(pVendor, "ATI"))
		m_Vendor = RD_VENDOR_ATI;
	else if (StringFind(pVendor, "Intel"))
		m_Vendor = RD_VENDOR_INTEL;
	else if (StringFind(pVendor, "NVIDIA"))
		m_Vendor = RD_VENDOR_NVIDIA;
	else
		m_Vendor = RD_VENDOR_OTHER;

	F_TRACE("Initializing render device: %s by %s\n", pDevice, pVendor);

	// Initialize OpenGL
	glClearColor(0.0f, 0.0f, 0.0f, 1.0f);
	glClearDepth(1);
	glClearStencil(0);

	glColorMask(1,1,1,1);
	glDepthMask(1);
	glStencilMask(~0);

	glHint(GL_PERSPECTIVE_CORRECTION_HINT, GL_NICEST);
	glPolygonMode(GL_FRONT_AND_BACK, GL_FILL);
	glPixelStorei(GL_PACK_ALIGNMENT, 1);
	glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
	glDepthFunc(GL_LESS);
	glCullFace(GL_BACK);
	glFrontFace(GL_CCW);

	glDisable(GL_FOG);
	glDisable(GL_BLEND);
	glDisable(GL_LIGHTING);
	glDisable(GL_STENCIL_TEST);
	glDisable(GL_ALPHA_TEST);
	glDisable(GL_TEXTURE_2D);

	glEnable(GL_DEPTH_TEST);
	glEnable(GL_CULL_FACE);

	glReadBuffer(GL_BACK);
	glDrawBuffer(GL_BACK);

	glColor4ub(255, 255, 255, 255);
	glLoadIdentity();
	glViewport(0, 0, Width, Height);

	ReplicateAttrib(m_Attrib, true);

	RD_CHECKERRORS();

	return true;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Name:		WaitDevice
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void NFramework::CRenderDevice::WaitDevice()
{
	glFlush();
	glFinish();
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Name:		PageFlip
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void NFramework::CRenderDevice::PageFlip()
{
	RD_CHECKERRORS();

	glfwSwapBuffers();
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Name:		GetPrimary
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
CRenderDevice* NFramework::CRenderDevice::GetPrimary()
{
	return &ms_PrimaryDeivce;
}


// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Name:		SetClearColor
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void NFramework::CRenderDevice::SetClearColor(const vec4 &ClearColor)
{
	glClearColor(ClearColor[0], ClearColor[1], ClearColor[2], ClearColor[3]);
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Name:		ClearBuffers
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void NFramework::CRenderDevice::ClearBuffers(int ClearFlags)
{
	ClearFlags = TranslateClearFlags(ClearFlags);

	glClear(ClearFlags);
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Name:		RenderVertexBuffer
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void NFramework::CRenderDevice::RenderVertexBuffer(CVertexBuffer *pVB, CRenderAttrib &rAttrib)
{
	ReplicateAttrib(rAttrib);

	glBindBuffer(GL_ARRAY_BUFFER, pVB->m_hVB);
	glDrawArrays(GL_QUADS, 0, 4);
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Name:		RenderVertexBuffer
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void NFramework::CRenderDevice::RenderVertexBuffer(CVertexBuffer *pVB, CIndexBuffer *pIB, CRenderAttrib &rAttrib, int iStart, int nCount)
{
	ReplicateAttrib(rAttrib);

	glBindBuffer(GL_ARRAY_BUFFER, pVB->m_hVB);
	glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, pIB->m_hIB);
	glDrawElements(GL_TRIANGLES, nCount, GL_UNSIGNED_SHORT, (void*)(iStart*2));
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Name:		ReplicateAttrib
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void NFramework::CRenderDevice::ReplicateAttrib(CRenderAttrib &rAttrib, bool bForce)
{
	// Z-Test
	if (m_Attrib.m_ZTest != rAttrib.m_ZTest || bForce)
	{
		m_Attrib.m_ZTest = rAttrib.m_ZTest;
		ReplicateZTest(m_Attrib.m_ZTest);
	}
	// Cull mode
	if (m_Attrib.m_CullMode != rAttrib.m_CullMode || bForce)
	{
		m_Attrib.m_CullMode = rAttrib.m_CullMode;
		ReplicateCullMode(m_Attrib.m_CullMode);
	}
	// Blend mode
	if (m_Attrib.m_BlendMode != rAttrib.m_BlendMode || bForce)
	{
		m_Attrib.m_BlendMode = rAttrib.m_BlendMode;
		ReplicateBlendMode(m_Attrib.m_BlendMode);
	}
	// Raster mode
	if (m_Attrib.m_RasterMode != rAttrib.m_RasterMode || bForce)
	{
		m_Attrib.m_RasterMode = rAttrib.m_RasterMode;
		ReplicateRasterMode(m_Attrib.m_RasterMode);
	}
	// Z-Write
	if (m_Attrib.m_bWriteZ != rAttrib.m_bWriteZ || bForce)
	{
		m_Attrib.m_bWriteZ = rAttrib.m_bWriteZ;
		if (m_Attrib.m_bWriteZ)
			glDepthMask(1);
		else
			glDepthMask(0);
	}
	// Color write
	if (m_Attrib.m_bWriteColor != rAttrib.m_bWriteColor || bForce)
	{
		m_Attrib.m_bWriteColor = rAttrib.m_bWriteColor;
		if (m_Attrib.m_bWriteColor)
			glColorMask(1, 1, 1, 1);
		else
			glColorMask(0, 0, 0, 0);
	}
	// Stencil
	if (m_Attrib.m_bStencil != rAttrib.m_bStencil || bForce)
	{
		m_Attrib.m_bStencil = rAttrib.m_bStencil;
		if (m_Attrib.m_bStencil)
			glEnable(GL_STENCIL_TEST);
		else
			glDisable(GL_STENCIL_TEST);
	}
	if (m_Attrib.m_bStencil)
	{
		// Stencil test
		if (m_Attrib.m_StencilTest != rAttrib.m_StencilTest)
		{
			m_Attrib.m_StencilTest = rAttrib.m_StencilTest;

			int FrontTest = (m_Attrib.m_StencilTest)      & 0x0F;
			int BackTest = (m_Attrib.m_StencilTest >>  4) & 0x0F;
			int Ref = (m_Attrib.m_StencilTest      >>  8) & 0xFF;
			int Mask = (m_Attrib.m_StencilTest     >> 16) & 0xFF;

			FrontTest = TranslateStencilTest(ERenderDeviceStencilTest(FrontTest));
			BackTest = TranslateStencilTest(ERenderDeviceStencilTest(BackTest));

			glStencilFuncSeparate(FrontTest, BackTest, Ref, Mask);
		}
		// Stencil operation for back faces
		if (m_Attrib.m_StencilOpBack != rAttrib.m_StencilOpBack)
		{
			m_Attrib.m_StencilOpBack = rAttrib.m_StencilOpBack;

			int StencilFail	= (m_Attrib.m_StencilOpBack) & 0xF;
			int ZFail = (m_Attrib.m_StencilOpBack >> 4)  & 0xF;
			int ZPass = (m_Attrib.m_StencilOpBack >> 8)  & 0xF;

			StencilFail = TranslateStencilOp(ERenderDeviceStencilOp(StencilFail));
			ZFail = TranslateStencilOp(ERenderDeviceStencilOp(ZFail));
			ZPass = TranslateStencilOp(ERenderDeviceStencilOp(ZPass));

			glStencilOpSeparate(GL_BACK, StencilFail, ZFail, ZPass);
		}
		// Stencil operation for front faces
		if (m_Attrib.m_StencilOpFront != rAttrib.m_StencilOpFront)
		{
			m_Attrib.m_StencilOpFront = rAttrib.m_StencilOpFront;

			int StencilFail	= (m_Attrib.m_StencilOpFront) & 0xF;
			int ZFail = (m_Attrib.m_StencilOpFront >> 4)  & 0xF;
			int ZPass = (m_Attrib.m_StencilOpFront >> 8)  & 0xF;

			StencilFail = TranslateStencilOp(ERenderDeviceStencilOp(StencilFail));
			ZFail = TranslateStencilOp(ERenderDeviceStencilOp(ZFail));
			ZPass = TranslateStencilOp(ERenderDeviceStencilOp(ZPass));

			glStencilOpSeparate(GL_FRONT, StencilFail, ZFail, ZPass);
		}
	}
	// Shader
	if (m_Attrib.m_pShader != rAttrib.m_pShader || bForce)
	{
		m_Attrib.m_pShader = rAttrib.m_pShader;

		if (m_Attrib.m_pShader)
			glUseProgramObjectARB(m_Attrib.m_pShader->m_hProgram);
		else
			glUseProgramObjectARB(0);
	}
	// Shader attribs
	for (int i = 0; i < RD_MAX_SHADERATTRIBS; i++)
	{
		if (m_Attrib.m_ShaderAttribs[i] != rAttrib.m_ShaderAttribs[i] || bForce)
		{
			m_Attrib.m_ShaderAttribs[i] = rAttrib.m_ShaderAttribs[i];

			if (m_Attrib.m_ShaderAttribs[i] > 0)
			{
				uint64 ShaderAttrib = m_Attrib.m_ShaderAttribs[i];

				int Offset = (ShaderAttrib) & 0xFFFFFFFF;
				int Stride = (ShaderAttrib >> 32) & 0xFF;
				int nComp = (ShaderAttrib >> 40) & 0xFF;
				int Type = (ShaderAttrib >> 48) & 0xFF;

				Type = TranslateDataType((ERenderDeviceDataType)Type);

				glEnableVertexAttribArray(i);
				glVertexAttribPointer(i, nComp, Type, GL_FALSE, Stride, (void*)Offset);
			}
			else
				glDisableVertexAttribArray(i);
		}
	}
	// Textures
	for (int i = 0; i < RD_MAX_TEXTURES; i++)
	{
		if (m_Attrib.m_Textures[i] != rAttrib.m_Textures[i] || bForce)
		{
			m_Attrib.m_Textures[i] = rAttrib.m_Textures[i];

			glActiveTexture(GL_TEXTURE0 + i);

			if (m_Attrib.m_Textures[i])
				glBindTexture(m_Attrib.m_Textures[i]->m_Target, m_Attrib.m_Textures[i]->m_hTexture);
			else
				glBindTexture(GL_TEXTURE_2D, 0);
		}
	}

	RD_CHECKERRORS();
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Name:		ReplicateZTest
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void NFramework::CRenderDevice::ReplicateZTest(int ZTest)
{
	switch (ZTest)
	{
	case RD_ZTEST_LESS:
		glDepthFunc(GL_LESS);
		break;
	case RD_ZTEST_LESS_EQUAL:
		glDepthFunc(GL_LEQUAL);
		break;
	case RD_ZTEST_EQUAL:
		glDepthFunc(GL_EQUAL);
		break;
	case RD_ZTEST_NOT_EQUAL:
		glDepthFunc(GL_NOTEQUAL);
		break;
	case RD_ZTEST_GREATER:
		glDepthFunc(GL_GREATER);
		break;
	case RD_ZTEST_GREATER_EQUAL:
		glDepthFunc(GL_GEQUAL);
		break;
	case RD_ZTEST_ALWAYS:
		glDepthFunc(GL_ALWAYS);
		break;
	}
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Name:		ReplicateCullMode
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void NFramework::CRenderDevice::ReplicateCullMode(int CullMode)
{
	switch (CullMode)
	{
	case RD_CULLMODE_NEVER:
		glDisable(GL_CULL_FACE);
		break;
	case RD_CULLMODE_BACKFACE:
		glEnable(GL_CULL_FACE);
		glCullFace(GL_BACK);
		break;
	case RD_CULLMODE_FRONTFACE:
		glEnable(GL_CULL_FACE);
		glCullFace(GL_FRONT);
		break;
	}
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Name:		ReplicateBlendMode
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void NFramework::CRenderDevice::ReplicateBlendMode(int BlendMode)
{
	switch (BlendMode)
	{
	case RD_BLENDMODE_REPLACE:
		glDisable(GL_BLEND);
		break;
	case RD_BLENDMODE_ADD:
		glEnable(GL_BLEND);
		glBlendFunc(GL_ONE, GL_ONE);
		break;
	case RD_BLENDMODE_MODULATE:
		glEnable(GL_BLEND);
		glBlendFunc(GL_ZERO, GL_SRC_COLOR);
		break;
	case RD_BLENDMODE_ALPHAADD:
		glEnable(GL_BLEND);
		glBlendFunc(GL_SRC_ALPHA, GL_ONE);
		break;
	case RD_BLENDMODE_ALPHABLEND:
		glEnable(GL_BLEND);
		glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
		break;
	case RD_BLENDMODE_PREMULT_ALPHABLEND:
		glEnable(GL_BLEND);
		glBlendFunc(GL_ONE, GL_ONE_MINUS_SRC_ALPHA);
		break;
	}
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Name:		ReplicateRasterMode
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void NFramework::CRenderDevice::ReplicateRasterMode(int RasterMode)
{
	switch (RasterMode)
	{
	case RD_RASTERMODE_WIRE:
		glPolygonMode(GL_FRONT_AND_BACK, GL_LINE);
		break;
	case RD_RASTERMODE_FILL:
		glPolygonMode(GL_FRONT_AND_BACK, GL_FILL);
		break;
	}
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Name:		SetRenderTarget
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void NFramework::CRenderDevice::SetRenderTarget(const CRenderTarget &Rt)
{
	F_SCOPE(CRenderDevice::SetRenderTarget);

	const uint DrawBuffersConstants[] =
	{
		GL_COLOR_ATTACHMENT0_EXT, GL_COLOR_ATTACHMENT1_EXT,
		GL_COLOR_ATTACHMENT2_EXT, GL_COLOR_ATTACHMENT3_EXT,
		GL_COLOR_ATTACHMENT4_EXT, GL_COLOR_ATTACHMENT5_EXT,
		GL_COLOR_ATTACHMENT6_EXT, GL_COLOR_ATTACHMENT7_EXT
	};

 	glViewport(0, 0, Rt.GetWidth(), Rt.GetHeight());
	glBindFramebufferEXT(GL_FRAMEBUFFER_EXT, Rt.m_hRenderTarget);

	if (Rt.HasColorTexture())
	{
		glDrawBuffers(Rt.GetNumColorTextures(), DrawBuffersConstants);
		glReadBuffer(GL_COLOR_ATTACHMENT0_EXT);
	}
	else
	{
		glDrawBuffer(GL_NONE);
		glReadBuffer(GL_NONE);
	}

	RD_CHECKERRORS();
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Name:		SetMainRenderTarget
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void NFramework::CRenderDevice::SetMainRenderTarget()
{
	F_SCOPE(CRenderDevice::SetMainRenderTarget);

	glViewport(0, 0, m_Width, m_Height);
	glBindFramebufferEXT(GL_FRAMEBUFFER_EXT, 0);

	glDrawBuffer(GL_BACK);
	glReadBuffer(GL_BACK);

	RD_CHECKERRORS();
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Name:		RD_CheckErrors
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void NFramework::RD_CheckErrors(const char *pFile, int Line)
{
#ifndef CONF_RELEASE
	int Error;

	while ((Error = glGetError()) != GL_NO_ERROR)
	{
		F_TRACE("%s", pFile);
		F_TRACE(" (%i) : OpenGL error ", Line);

		switch (Error)
		{
			case GL_INVALID_ENUM:							F_TRACE("'GL_INVALID_ENUM'"); break;
			case GL_INVALID_VALUE:							F_TRACE("'GL_INVALID_VALUE'"); break;
			case GL_INVALID_OPERATION:						F_TRACE("'GL_INVALID_OPERATION'"); break;
			case GL_STACK_OVERFLOW:							F_TRACE("'GL_STACK_OVERFLOW'"); break;
			case GL_STACK_UNDERFLOW:						F_TRACE("'GL_STACK_UNDERFLOW'"); break;
			case GL_OUT_OF_MEMORY:							F_TRACE("'GL_OUT_OF_MEMORY'"); break;
			case GL_INVALID_FRAMEBUFFER_OPERATION_EXT:		F_TRACE("'GL_INVALID_FRAMEBUFFER_OPERATION_EXT'"); break;
			default:										F_TRACE("UNKNOWN ERROR (FIXME)"); break;
		};

		F_TRACE(" catched\n");
	}
#endif
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Name:		TranslateVBType
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
int CRenderDevice::TranslateVBType(ERenderDeviceBufferType VBType)
{
	switch (VBType)
	{
		case RD_VBTYPE_STATIC: return GL_STATIC_DRAW;
		case RD_VBTYPE_DYNAMIC: return GL_DYNAMIC_DRAW;
	}

	F_BREAKPOINT();
	return 0;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Name:		TranslateDataType
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
int CRenderDevice::TranslateDataType(ERenderDeviceDataType DataType)
{
	switch (DataType)
	{
		case RD_DATATYPE_INT8:		return GL_BYTE;
		case RD_DATATYPE_INT16:		return GL_SHORT;
		case RD_DATATYPE_INT32:		return GL_INT;
		case RD_DATATYPE_UINT8:		return GL_UNSIGNED_BYTE;
		case RD_DATATYPE_UINT16:	return GL_UNSIGNED_SHORT;
		case RD_DATATYPE_UINT32:	return GL_UNSIGNED_INT;
		case RD_DATATYPE_FLOAT32:	return GL_FLOAT;
	}

	F_BREAKPOINT();
	return 0;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Name:		TranslateClearFlags
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
int CRenderDevice::TranslateClearFlags(int ClearFlags)
{
	int glClearFlags = 0;

	if (ClearFlags & RD_CLEARFLAG_COLOR)
		glClearFlags |= GL_COLOR_BUFFER_BIT;
	if (ClearFlags & RD_CLEARFLAG_DEPTH)
		glClearFlags |= GL_DEPTH_BUFFER_BIT;
	if (ClearFlags & RD_CLEARFLAG_STENCIL)
		glClearFlags |= GL_STENCIL_BUFFER_BIT;

	return glClearFlags;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Name:		TranslateStencilOp
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
int CRenderDevice::TranslateStencilOp(ERenderDeviceStencilOp StencilOp)
{
	switch (StencilOp)
	{
		case RD_STENCILOP_ZERO:			return GL_ZERO;
		case RD_STENCILOP_KEEP:			return GL_KEEP;
		case RD_STENCILOP_REPLACE:		return GL_REPLACE;
		case RD_STENCILOP_INCR:			return GL_INCR;
		case RD_STENCILOP_DECR:			return GL_DECR;
		case RD_STENCILOP_INCR_WRAP:	return GL_INCR_WRAP;
		case RD_STENCILOP_DECR_WRAP:	return GL_DECR_WRAP;
		case RD_STENCILOP_INVERT:		return GL_INVERT;
	}

	F_BREAKPOINT();
	return 0;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Name:		TranslateStencilTest
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
int CRenderDevice::TranslateStencilTest(ERenderDeviceStencilTest StencilTest)
{
	switch (StencilTest)
	{
		case RD_STENCILTEST_LESS:			return GL_LESS;
		case RD_STENCILTEST_LESS_EQUAL:		return GL_LEQUAL;
		case RD_STENCILTEST_EQUAL:			return GL_EQUAL;
		case RD_STENCILTEST_NOT_EQUAL:		return GL_NOTEQUAL;
		case RD_STENCILTEST_GREATER:		return GL_GREATER;
		case RD_STENCILTEST_GREATER_EQUAL:	return GL_GEQUAL;
		case RD_STENCILTEST_ALWAYS:			return GL_ALWAYS;
	}

	F_BREAKPOINT();
	return 0;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Name:		TranslateAccessMode
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
int CRenderDevice::TranslateAccessMode(ERenderDeviceAccessMode AccessMode)
{
	switch (AccessMode)
	{
		case RD_ACCESSMODE_READ: return GL_READ_ONLY;
		case RD_ACCESSMODE_WRITE: return GL_WRITE_ONLY;
		case RD_ACCESSMODE_READ_WRITE: return GL_READ_WRITE;
	}

	F_BREAKPOINT();
	return 0;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Name:		TranslateFmtColor
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
int CRenderDevice::TranslateFmtColor(ERenderDeviceFmtColor FmtColor)
{
	switch (FmtColor)
	{
		case RD_FMT_LUMINANCE8:		return GL_LUMINANCE8;
		case RD_FMT_RGB8:			return GL_RGB8;
		case RD_FMT_RGBA8:			return GL_RGBA8;
		case RD_FMT_RGB10_A2:		return GL_RGB10_A2;
		case RD_FMT_LUMINANCE16F:	return GL_LUMINANCE16F_ARB;
		case RD_FMT_LUMINANCE32F:	return GL_LUMINANCE32F_ARB;
		case RD_FMT_RGBA16F:		return GL_RGBA16F;
		case RD_FMT_RGBA32F:		return GL_RGBA32F;
	}

	F_BREAKPOINT();
	return 0;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Name:		TranslateFmtDepth
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
int CRenderDevice::TranslateFmtDepth(ERenderDeviceFmtDepth FmtDepth)
{
	switch (FmtDepth)
	{
		case RD_ZFMT_Z16:		return GL_DEPTH_COMPONENT16;
		case RD_ZFMT_Z24:		return GL_DEPTH_COMPONENT24;
		case RD_ZFMT_Z32:		return GL_DEPTH_COMPONENT32;
		case RD_ZFMT_Z24_S8:	return GL_DEPTH24_STENCIL8;
	}

	F_BREAKPOINT();
	return 0;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Name:		TranslateTexClamp
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
int NFramework::CRenderDevice::TranslateTexClamp(ERenderDeviceTexClamp TexClamp)
{
	switch (TexClamp)
	{
		case RD_CLAMP_NOCLAMP:	return GL_REPEAT;
		case RD_CLAMP_CLAMPEDGE:	return GL_CLAMP_TO_EDGE;
	}

	F_BREAKPOINT();
	return 0;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Name:		TranslateTexFilter
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
int NFramework::CRenderDevice::TranslateTexFilter(ERenderDeviceTexFilter TexFilter)
{
	switch (TexFilter)
	{
		case RD_FILTER_NEAREST:		return GL_NEAREST;
		case RD_FILTER_BILINEAR:		return GL_LINEAR;
		case RD_FILTER_TRILINEAR:	return GL_LINEAR_MIPMAP_LINEAR;
	}

	F_BREAKPOINT();
	return 0;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Name:		TranslateTexture
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
int NFramework::CRenderDevice::TranslateTexture(ERenderDeviceTexture Tex)
{
	switch (Tex)
	{
		case RD_TEXTURE_2D:			return GL_TEXTURE_2D;
		case RD_TEXTURE_3D:			return GL_TEXTURE_3D;
		case RD_TEXTURE_CUBEMAP:	return GL_TEXTURE_CUBE_MAP;
	}

	F_BREAKPOINT();
	return 0;
}












//////////////////////////////////////////////////////////////////////////

using namespace NGraphicsKit;

static CDisplayContext g_Context;

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	OnContextResize
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void NFramework::NGraphicsKit::OnContextResize(int w, int h)
{
	g_Context.m_Width = w;
	g_Context.m_Height = h;
	g_Context.Signal_OnResize(g_Context);
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	OnContextDestroy
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
int NFramework::NGraphicsKit::OnContextDestroy()
{
	g_Context.m_bAlive = false;
	return 0;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	CreateContext
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
bool NGraphicsKit::CreateContext(const char *pName, int Width, int Height, int ColorBits, int DepthBits, int StencilBits, int Flags /*= 0*/)
{
	return g_Context.Create(pName, Width, Height, ColorBits, DepthBits, StencilBits, Flags);
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	GetDisplayContext
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
CDisplayContext& NGraphicsKit::GetDisplayContext()
{
	return g_Context;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	Create
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
bool NGraphicsKit::CDisplayContext::Create(const char *pName, int Width, int Height, int ColorBits, int DepthBits, int StencilBits, int Flags)
{
	m_bAlive = true;
	m_Width = Width;
	m_Height = Height;
	m_ColorBufferBits = ColorBits;
	m_DepthBufferBits = DepthBits;
	m_StencilBufferBits = StencilBits;
	m_bFullscreen = (Flags & FLAG_FULLSCREEN) > 0;
	m_hShader = 0;

	//glfwOpenWindowHint(GLFW_WINDOW_NO_RESIZE, true);

	if (!glfwOpenWindow(Width, Height, 8, 8, 8, 8, DepthBits, StencilBits, m_bFullscreen ? GLFW_FULLSCREEN : GLFW_WINDOW))
		return false;

	glfwSetWindowTitle(pName);
	glfwSetWindowSizeCallback(OnContextResize);
	glfwSetWindowCloseCallback(OnContextDestroy);

	if (glewInit() != GLEW_OK)
		return false;

	CheckError();

	// Check vendor
	const char *pDevice = (const char *)glGetString(GL_RENDERER);
	const char *pVendor = (const char *)glGetString(GL_VENDOR);

	if (StringFind(pVendor, "ATI"))
		m_Vendor = VENDOR_ATI;
	else if (StringFind(pVendor, "NVIDIA"))
		m_Vendor = VENDOR_NVIDIA;
	else
		m_Vendor = VENDOR_OTHER;

	F_TRACE("Initializing graphics device: %s by %s\n", pDevice, pVendor);

	// Init OpenGL States
	glClearColor(0.0f, 0.0f, 0.0f, 1.0f);
	glClearDepth(1);
	glClearStencil(0);

	glColorMask(1,1,1,1);
	glDepthMask(1);
	glStencilMask(~0);

	glHint(GL_PERSPECTIVE_CORRECTION_HINT, GL_NICEST);
	glPolygonMode(GL_FRONT_AND_BACK, GL_FILL);
	glPixelStorei(GL_PACK_ALIGNMENT, 1);
	glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
	glDepthFunc(GL_LESS);
	glCullFace(GL_BACK);
	glFrontFace(GL_CCW);

	glDisable(GL_FOG);
	glDisable(GL_BLEND);
	glDisable(GL_LIGHTING);
	glDisable(GL_STENCIL_TEST);
	glDisable(GL_ALPHA_TEST);
	glDisable(GL_TEXTURE_2D);

	glEnable(GL_DEPTH_TEST);
	glEnable(GL_CULL_FACE);

	glReadBuffer(GL_BACK);
	glDrawBuffer(GL_BACK);

	glColor4ub(255, 255, 255, 255);
	glLoadIdentity();
	glEnableClientState(GL_VERTEX_ARRAY);

	glViewport(0, 0, Width, Height);

	CheckError();

	return true;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	Destroy
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
bool NGraphicsKit::CDisplayContext::Destroy()
{
	m_bAlive = false;
	return true;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	SwapBuffers
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void NGraphicsKit::CDisplayContext::SwapBuffers()
{
	F_SCOPE(CDisplayContext::SwapBuffers);

	glfwSwapBuffers();

//	g_DebuggerData.m_NumDrawCalls = 0;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	Capture
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void NGraphicsKit::CDisplayContext::Capture(CImage &Image)
{
	Image.Create(CImage::FMT_RGB8, m_Width, m_Height);

	glReadPixels(0, 0, m_Width, m_Height, GL_RGB, GL_UNSIGNED_BYTE, Image.GetPtr());
}

///////////////////////////////////////////////////////////////////

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	WaitForGPU
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void NGraphicsKit::WaitForGPU()
{
	glFlush();
	glFinish();
}

#ifndef D_CONF_RELEASE
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	CheckErrorImpl
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
bool NGraphicsKit::CheckErrorImpl(const char *pFile, int Line)
{
	int Error;

	while ((Error = glGetError()) != GL_NO_ERROR)
	{
		F_TRACE("%s", pFile);
		F_TRACE(" (%i) : OpenGL error ", Line);

		switch (Error)
		{
			case GL_INVALID_ENUM:							F_TRACE("'GL_INVALID_ENUM'"); break;
			case GL_INVALID_VALUE:							F_TRACE("'GL_INVALID_VALUE'"); break;
			case GL_INVALID_OPERATION:						F_TRACE("'GL_INVALID_OPERATION'"); break;
			case GL_STACK_OVERFLOW:							F_TRACE("'GL_STACK_OVERFLOW'"); break;
			case GL_STACK_UNDERFLOW:						F_TRACE("'GL_STACK_UNDERFLOW'"); break;
			case GL_OUT_OF_MEMORY:							F_TRACE("'GL_OUT_OF_MEMORY'"); break;
			case GL_INVALID_FRAMEBUFFER_OPERATION_EXT:		F_TRACE("'GL_INVALID_FRAMEBUFFER_OPERATION_EXT'"); break;
			default:										F_TRACE("UNKNOWN ERROR (FIXME)"); break;
		};

		F_TRACE(" catched\n");
	}

	return true;
}
#endif

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	IsVendor
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
bool NGraphicsKit::IsVendor(EVendor Vendor)
{
	return g_Context.GetVendor() == Vendor;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	GetModelviewMatrix
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void NGraphicsKit::GetModelviewMatrix(fp32 *pMatrix)
{
	glGetFloatv(GL_MODELVIEW_MATRIX, pMatrix);
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	GetProjectionMatrix
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void NGraphicsKit::GetProjectionMatrix(fp32 *pMatrix)
{
	glGetFloatv(GL_PROJECTION_MATRIX, pMatrix);
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	MultPerspectiveProjection
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void NGraphicsKit::MultPerspectiveProjection(fp32 FOV, fp32 NearClip, fp32 FarClip)
{
	MultPerspectiveProjection(FOV, NearClip, FarClip, GetDisplayContext().GetAspectRatio());
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	MultPerspectiveProjection
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void NGraphicsKit::MultPerspectiveProjection(fp32 FOV, fp32 NearClip, fp32 FarClip, fp32 AspectRatio)
{
	gluPerspective(FOV, AspectRatio, NearClip, FarClip);
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	MultInfPerspectiveProjection
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void NGraphicsKit::MultInfPerspectiveProjection(fp32 FOV, fp32 NearClip)
{
	MultInfPerspectiveProjection(FOV, NearClip, GetDisplayContext().GetInvAspectRatio());
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	MultInfPerspectiveProjection
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void NGraphicsKit::MultInfPerspectiveProjection(fp32 Fov, fp32 NearClip, fp32 InvAspectRatio)
{
	fp32 f = 1.0f / Tan(Fov * FP32_PI / (180 * 2));

	fp32 InfProjectionMatrix[4][4] =
	{
		(1.0f / Tan(FP32_PI / 4.0f)) / (4.0f / 3.0f), 0, 0, 0,
		0, 1.0f / Tan(FP32_PI / 4.0f), 0, 0,
		0, 0, -1, -1,
		0, 0, -2, 0
	};

	InfProjectionMatrix[3][2] = -NearClip;
	InfProjectionMatrix[0][0] = f * InvAspectRatio;
	InfProjectionMatrix[1][1] = f;

	glMultMatrixf(&InfProjectionMatrix[0][0]);
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	MultOrthoProjection
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void NGraphicsKit::MultOrthoProjection(fp32 left, fp32 right, fp32 bottom, fp32 top, fp32 near, fp32 far)
{
	glOrtho(left, right, bottom, top, near, far);
	CheckError();
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	LoadPerspectiveProjection
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void NGraphicsKit::LoadPerspectiveProjection(fp32 FOV, fp32 NearClip, fp32 FarClip)
{
	glMatrixMode(GL_PROJECTION);
	glLoadIdentity();
	MultPerspectiveProjection(FOV, NearClip, FarClip, GetDisplayContext().GetAspectRatio());
	glMatrixMode(GL_MODELVIEW);
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	LoadPerspectiveProjection
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void NGraphicsKit::LoadPerspectiveProjection(fp32 FOV, fp32 NearClip, fp32 FarClip, fp32 AspectRatio)
{
	glMatrixMode(GL_PROJECTION);
	glLoadIdentity();
	MultPerspectiveProjection(FOV, NearClip, FarClip, AspectRatio);
	glMatrixMode(GL_MODELVIEW);
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	LoadInfPerspectiveProjection
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void NGraphicsKit::LoadInfPerspectiveProjection(fp32 FOV, fp32 NearClip)
{
	glMatrixMode(GL_PROJECTION);
	glLoadIdentity();
	MultInfPerspectiveProjection(FOV, NearClip);
	glMatrixMode(GL_MODELVIEW);
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	LoadOrthoProjection
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void NGraphicsKit::LoadOrthoProjection(fp32 near, fp32 far)
{
	glMatrixMode(GL_PROJECTION);
	glLoadIdentity();
	MultOrthoProjection(0, GetDisplayContext().GetWidth(), GetDisplayContext().GetHeight(), 0, near, far);
	glMatrixMode(GL_MODELVIEW);
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	LoadOrthoProjection
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void NGraphicsKit::LoadOrthoProjection(fp32 left, fp32 right, fp32 bottom, fp32 top, fp32 near, fp32 far)
{
	glMatrixMode(GL_PROJECTION);
	glLoadIdentity();
	MultOrthoProjection(left, right, bottom, top, near, far);
	glMatrixMode(GL_MODELVIEW);
}

/*
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	DrawBillboard
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void NGraphics::DrawBillboard(const vec3 &Position, fp32 Size)
{
	static vec3 v[4];
	static fp32 Modelview[16];

	GetModelviewMatrix(Modelview);

	// Billboard
	vec3 Right(Modelview[0], Modelview[4], Modelview[8]);
	vec3 Up(Modelview[1], Modelview[5], Modelview[9]);

	v[0] = Position - Size*(Right + Up);
	v[1] = Position + Size*(Right - Up);
	v[2] = Position + Size*(Right + Up);
	v[3] = Position + Size*(Up - Right);

	glBegin(GL_QUADS);
	glTexCoord2i(0, 1);
	glVertex3f(v[0].x, v[0].y, v[0].z);
	glTexCoord2i(1, 1);
	glVertex3f(v[1].x, v[1].y, v[1].z);
	glTexCoord2i(1, 0);
	glVertex3f(v[2].x, v[2].y, v[2].z);
	glTexCoord2i(0, 0);
	glVertex3f(v[3].x, v[3].y, v[3].z);
	glEnd();
}
*/

void NGraphicsKit::Clear(int Buffers)									{ glClear(Buffers); }

void NGraphicsKit::ResetModelViewMatrix()								{ glLoadIdentity(); }

void NGraphicsKit::PushTransform()										{ glPushMatrix(); }
void NGraphicsKit::PushProjection()										{ glMatrixMode(GL_PROJECTION); glPushMatrix(); glMatrixMode(GL_MODELVIEW); }
void NGraphicsKit::PopTransform()										{ glPopMatrix(); }
void NGraphicsKit::PopProjection()										{ glMatrixMode(GL_PROJECTION); glPopMatrix(); glMatrixMode(GL_MODELVIEW); }

void NGraphicsKit::SetViewport(int x, int y, int w, int h)				{ glViewport(x, y, w, h); }
void NGraphicsKit::RestoreViewport()									{ glViewport(0, 0, GetDisplayContext().GetWidth(), GetDisplayContext().GetHeight()); }

void NGraphicsKit::SetColorWrite(bool b)								{ glColorMask(b, b, b, b); }
void NGraphicsKit::SetClearColor(fp32 a, fp32 b, fp32 c, fp32 d)		{ glClearColor(a, b, c, d); }

void NGraphicsKit::SetAlphaTest(bool b)									{ if(b) glEnable(GL_ALPHA_TEST); else glDisable(GL_ALPHA_TEST); }
void NGraphicsKit::SetAlphaFunc(EAlphaFunc Func, fp32 Ref)				{ glAlphaFunc(Func, Ref); }
void NGraphicsKit::SetDepthTest(bool b)									{ if(b) glEnable(GL_DEPTH_TEST); else glDisable(GL_DEPTH_TEST); }
void NGraphicsKit::SetDepthWrite(bool b)								{ glDepthMask(b); }
void NGraphicsKit::SetDepthFunc(EDepthFunc Func)						{ glDepthFunc(Func); }

void NGraphicsKit::SetClearStencil(int s)								{ glClearStencil(s); }
void NGraphicsKit::SetStencilTest(bool b)								{ if(b) glEnable(GL_STENCIL_TEST); else glDisable(GL_STENCIL_TEST); }
void NGraphicsKit::SetStencilMask(int m)								{ glStencilMask(m); }
void NGraphicsKit::SetStencilOp(EStencilOp Fail, EStencilOp ZFail, EStencilOp ZPass)		{ glStencilOp(Fail, ZFail, ZPass); }
void NGraphicsKit::SetStencilOpBack(EStencilOp Fail, EStencilOp ZFail, EStencilOp ZPass)	{ glStencilOpSeparate(GL_BACK, Fail, ZFail, ZPass); }
void NGraphicsKit::SetStencilOpFront(EStencilOp Fail, EStencilOp ZFail, EStencilOp ZPass)	{ glStencilOpSeparate(GL_FRONT, Fail, ZFail, ZPass); }
void NGraphicsKit::SetStencilFunc(EStencilFunc Func, int Ref, int Mask)			{ glStencilFunc(Func, Ref, Mask); }
void NGraphicsKit::SetStencilFunc(EStencilFunc FrontFunc, EStencilFunc BackFunc, int Ref, int Mask) { glStencilFuncSeparate(FrontFunc, BackFunc, Ref, Mask); }

void NGraphicsKit::PushStates()											{ glPushAttrib(GL_ALL_ATTRIB_BITS); }
void NGraphicsKit::PopStates()											{ glPopAttrib(); }

void NGraphicsKit::EnableBlend(EBlendFunc s, EBlendFunc d)				{ glEnable(GL_BLEND); glBlendFunc(s, d); }
void NGraphicsKit::DisableBlend()										{ glDisable(GL_BLEND); }

void NGraphicsKit::SetPolygonMode(EPolygonMode Mode)					{ glPolygonMode(GL_FRONT_AND_BACK, Mode); }

void NGraphicsKit::EnablePolygonOffset(float Factor, float Unit)		{ glPolygonOffset(Factor, Unit); glEnable(GL_POLYGON_OFFSET_FILL); }
void NGraphicsKit::DisablePolygonOffset()								{ glDisable(GL_POLYGON_OFFSET_FILL); }

void NGraphicsKit::EnableScissorTest(int x0, int y0, int x1, int y1)	{ glEnable(GL_SCISSOR_TEST); glScissor(x0, GetDisplayContext().GetHeight()-y1, x1-x0, y1-y0); }
void NGraphicsKit::DisableScissorTest()									{ glDisable(GL_SCISSOR_TEST); }

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	SetShader
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void NFramework::NGraphicsKit::SetShader(CShader &Shader)
{
	SetShader(&Shader);
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	SetShader
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void NFramework::NGraphicsKit::SetShader(CShader *pShader)
{
	F_SCOPE(NGraphicsKit::SetShader);

	int Handle = pShader != 0x0 ? pShader->GetHandle() : 0;

	GetDisplayContext().SetShader(Handle);
	glUseProgramObjectARB(Handle);
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	SetShaderConstant
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void NFramework::NGraphicsKit::SetShaderConstant(const char *pName, int Value, int Count)
{
	int Location = glGetUniformLocationARB(GetDisplayContext().GetBoundShader(), pName);
	//Assert(Location != -1);
	glUniform1iv(Location, Count, &Value);
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	SetShaderConstant
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void NFramework::NGraphicsKit::SetShaderConstant(const char *pName, fp32 Value, int Count)
{
	int Location = glGetUniformLocationARB(GetDisplayContext().GetBoundShader(), pName);
	//Assert(Location != -1);
	glUniform1fv(Location, Count, &Value);
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	SetShaderConstant
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void NFramework::NGraphicsKit::SetShaderConstant(const char *pName, const vec2 &Value, int Count)
{
	int Location = glGetUniformLocationARB(GetDisplayContext().GetBoundShader(), pName);
	//Assert(Location != -1);
	glUniform2fv(Location, Count, &Value.x);
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	SetShaderConstant
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void NFramework::NGraphicsKit::SetShaderConstant(const char *pName, const vec3 &Value, int Count)
{
	int Location = glGetUniformLocationARB(GetDisplayContext().GetBoundShader(), pName);
	//Assert(Location != -1);
	glUniform3fvARB(Location, Count, &Value.x);
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	SetShaderConstant
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void NFramework::NGraphicsKit::SetShaderConstant(const char *pName, const vec4 &Value, int Count)
{
	int Location = glGetUniformLocationARB(GetDisplayContext().GetBoundShader(), pName);
	//Assert(Location != -1);
	glUniform4fvARB(Location, Count, &Value.x);
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	SetShaderConstant
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void NFramework::NGraphicsKit::SetShaderConstant(const char *pName, const ivec2 &Value, int Count)
{
	int Location = glGetUniformLocationARB(GetDisplayContext().GetBoundShader(), pName);
	//Assert(Location != -1);
	glUniform2ivARB(Location, Count, &Value.x);
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	SetShaderConstant
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void NFramework::NGraphicsKit::SetShaderConstant(const char *pName, const ivec3 &Value, int Count)
{
	int Location = glGetUniformLocationARB(GetDisplayContext().GetBoundShader(), pName);
	//Assert(Location != -1);
	glUniform3ivARB(Location, Count, &Value.x);
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	SetShaderConstant
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void NFramework::NGraphicsKit::SetShaderConstant(const char *pName, const ivec4 &Value, int Count)
{
	int Location = glGetUniformLocationARB(GetDisplayContext().GetBoundShader(), pName);
	//Assert(Location != -1);
	glUniform4ivARB(Location, Count, &Value.x);
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	SetShaderConstant
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void NFramework::NGraphicsKit::SetShaderConstant(const char *pName, const mat4 &Value, int Count)
{
	int Location = glGetUniformLocationARB(GetDisplayContext().GetBoundShader(), pName);
	//Assert(Location != -1);
	glUniformMatrix4fvARB(Location, Count, false, Value.GetPtr());
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	GetShaderConstantHandle
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
int NFramework::NGraphicsKit::GetShaderConstantHandle(const char *pName)
{
	return glGetUniformLocationARB(GetDisplayContext().GetBoundShader(), pName);
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	DrawVertexArray
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void NFramework::NGraphicsKit::DrawVertexArray(EPrimitive Primitive, const void *pVertexArray, int VertexSize, int Count, int Stride, EDataType Type)
{
	glVertexPointer(VertexSize, Type, Stride, pVertexArray);
	glDrawArrays(Primitive, 0, Count);

//	g_DebuggerData.m_NumDrawCalls++;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	DrawIndexedVertexArray
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void NFramework::NGraphicsKit::DrawIndexedVertexArray(EPrimitive Primitive, const uint16 *pIndexBuffer, uint16 IndexCount, const void *pVertexArray, int VertexSize, int Stride, EDataType Type)
{
	glVertexPointer(VertexSize, Type, Stride, pVertexArray);
	glDrawElements(Primitive, IndexCount, GL_UNSIGNED_SHORT, pIndexBuffer);

//	g_DebuggerData.m_NumDrawCalls++;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	GetVertexAttributeHandle
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
int NFramework::NGraphicsKit::GetVertexAttributeHandle(const char *pName)
{
	return glGetAttribLocation(GetDisplayContext().GetBoundShader(), pName);
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	EnableVertexAttribArray
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void NFramework::NGraphicsKit::EnableVertexAttribArray(int hHandle)
{
	if (hHandle != -1)
		glEnableVertexAttribArray(hHandle);
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	DisableVertexAttribArray
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void NFramework::NGraphicsKit::DisableVertexAttribArray(int hHandle)
{
	if (hHandle != -1)
		glDisableVertexAttribArray(hHandle);
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	SetVertexAttribArray
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void NFramework::NGraphicsKit::SetVertexAttribArray(int hHandle, const void *pAttribArray, int Size, int Stride, EDataType Type)
{
	if (hHandle != -1)
		glVertexAttribPointer(hHandle, Size, Type, GL_FALSE, Stride, pAttribArray);
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	SetRenderTarget
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void NFramework::NGraphicsKit::SetRenderTarget(const CRenderTarget &f)
{
	F_SCOPE(NGraphicsKit::SetRenderTarget);

	const uint DrawBuffersConstants[] =
	{
		GL_COLOR_ATTACHMENT0_EXT, GL_COLOR_ATTACHMENT1_EXT,
		GL_COLOR_ATTACHMENT2_EXT, GL_COLOR_ATTACHMENT3_EXT,
		GL_COLOR_ATTACHMENT4_EXT, GL_COLOR_ATTACHMENT5_EXT,
		GL_COLOR_ATTACHMENT6_EXT, GL_COLOR_ATTACHMENT7_EXT
	};

	glViewport(0, 0, f.GetWidth(), f.GetHeight());
	glBindFramebufferEXT(GL_FRAMEBUFFER_EXT, f.GetHandle());

	if (f.HasColorTexture())
	{
		glDrawBuffers(f.GetNumColorTextures(), DrawBuffersConstants);
		glReadBuffer(GL_COLOR_ATTACHMENT0_EXT);
	}
	else
	{
		glDrawBuffer(GL_NONE);
		glReadBuffer(GL_NONE);
	}

	CheckError();
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	SetMainRenderTarget
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void NFramework::NGraphicsKit::SetMainRenderTarget()
{
	F_SCOPE(NGraphicsKit::SetMainRenderTarget);

	glViewport(0, 0, GetDisplayContext().GetWidth(), GetDisplayContext().GetHeight());
	glBindFramebufferEXT(GL_FRAMEBUFFER_EXT, 0);

	glDrawBuffer(GL_BACK);
	glReadBuffer(GL_BACK);

	CheckError();
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	SetCullFace
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void NFramework::NGraphicsKit::SetCullFace(ECullFace Cull)
{
	switch (Cull)
	{
		case CULLFACE_NONE:
			glDisable(GL_CULL_FACE);
			break;
		case CULLFACE_BACK:
			glEnable(GL_CULL_FACE);
			glCullFace(GL_BACK);
			break;
		case CULLFACE_FRONT:
			glEnable(GL_CULL_FACE);
			glCullFace(GL_FRONT);
			break;
	}
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	LoadModelViewMatrix
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void NFramework::NGraphicsKit::LoadModelViewMatrix(const mat4 &m)
{
	glLoadMatrixf(m.GetPtr());
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	MultModelViewMatrix
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void NFramework::NGraphicsKit::MultModelViewMatrix(const mat4 &m)
{
	glMultMatrixf(m.GetPtr());
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	LoadProjectionMatrix
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void NFramework::NGraphicsKit::LoadProjectionMatrix(const mat4 &m)
{
	glMatrixMode(GL_PROJECTION);
	glLoadMatrixf(m.GetPtr());
	glMatrixMode(GL_MODELVIEW);
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Name:		VertexBuffer_Create
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
int NFramework::NGraphicsKit::VertexBuffer_Create(EVertexBufferType Type, int nBytes)
{
	uint hVB;

	glGenBuffers(1, &hVB);
	glBindBuffer(GL_ARRAY_BUFFER, hVB);
	glBufferData(GL_ARRAY_BUFFER, nBytes, 0x0, Type);
	glBindBuffer(GL_ARRAY_BUFFER, 0);

	CheckError();

	return hVB;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Name:		VertexBuffer_Update
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void NFramework::NGraphicsKit::VertexBuffer_Update(EVertexBufferType Type, int nBytes, void *pData)
{
	glBufferData(GL_ARRAY_BUFFER, nBytes, pData, Type);
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Name:		VertexBuffer_Lock
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void* NFramework::NGraphicsKit::VertexBuffer_Lock(EVertexBufferAccess Mode)
{
	return glMapBuffer(GL_ARRAY_BUFFER, Mode);
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Name:		VertexBuffer_Unlock
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void NFramework::NGraphicsKit::VertexBuffer_Unlock()
{
	glUnmapBuffer(GL_ARRAY_BUFFER);
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Name:		VertexBuffer_Bind
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void NFramework::NGraphicsKit::VertexBuffer_Bind(int hVB)
{
	glBindBuffer(GL_ARRAY_BUFFER, hVB);
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Name:		VertexBuffer_Destroy
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void NFramework::NGraphicsKit::VertexBuffer_Destroy(int hVB)
{
	glDeleteBuffers(1, (uint*)&hVB);
}
