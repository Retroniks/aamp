// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// File: renderdevice_gl.cpp
//
// Copyright (C) Markus Buretorp
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

#include <sdk/glew/glew.h>
//#include "gl3.h"
#include <sdk/glfw/include/GL/glfw.h>

#include <framework/render/renderdevice.h>
#include <framework/render/rendertarget.h>
#include <framework/render/vertexbuffer.h>
#include <framework/render/image.h>

#include "shadercontext_gl.h"

using namespace NFramework;

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Class:		COpenGLContext
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
class COpenGLContext
{
public:
	uint m_hShader;
	uint m_hIndexBuffer;
	uint m_hVertexBuffer;
} g_OpenGLContext;

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	OnContextResize
// Description: GLFW callback
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
static void OnContextResize(int w, int h)
{
	CRenderDevice *pDevice = CRenderDevice::GetPrimary();
	pDevice->OnContextResize(ivec2(w, h));
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	OnContextDestroy
// Description: GLFW callback
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
static int OnContextDestroy()
{
	CRenderDevice *pDevice = CRenderDevice::GetPrimary();
	pDevice->OnContextDestroy();

	return 0;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	ReplicateZTest
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
F_FORCEINLINE static void ReplicateZTest(int ZTest)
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
// Function:	ReplicateCullMode
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
F_FORCEINLINE static void ReplicateCullMode(int CullMode)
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
// Function:	ReplicateBlendMode
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
F_FORCEINLINE static void ReplicateBlendMode(int BlendMode)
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
	case RD_BLENDMODE_SCREEN:
		glEnable(GL_BLEND);
		glBlendFunc(GL_ONE, GL_ONE_MINUS_SRC_COLOR);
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
	case RD_BLENDMODE_ALPHABLEND_PREMULT:
		glEnable(GL_BLEND);
		glBlendFunc(GL_ONE, GL_ONE_MINUS_SRC_ALPHA);
		break;
	}
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	ReplicateRasterMode
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
F_FORCEINLINE static void ReplicateRasterMode(int RasterMode)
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
// Function:	ReplicateShaderUniform
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
static void ReplicateShaderUniform(const CShaderContext_GL::SShader *pShader, int iUniform, const CVariant &Variant)
{
	F_ASSERT(iUniform < pShader->m_nUniforms);

	int glUniform = pShader->m_hUniforms[iUniform];
	if (glUniform == -1)
		return;

	switch (Variant.GetType())
	{
	case CVariant::T_INT32:
		glUniform1iv(glUniform, 1, (int*)&Variant);
		break;
	case CVariant::T_FLOAT32:
		glUniform1fv(glUniform, 1, (fp32*)&Variant);
		break;
	case CVariant::T_VEC2:
		glUniform2fv(glUniform, 1, (fp32*)&Variant);
		break;
	case CVariant::T_VEC3:
		glUniform3fv(glUniform, 1, (fp32*)&Variant);
		break;
	case CVariant::T_VEC4:
		glUniform4fv(glUniform, 1, (fp32*)&Variant);
		break;
	case CVariant::T_MAT4:
		glUniformMatrix4fv(glUniform, 1, false, (fp32*)&Variant);
		break;
	}
}

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	CRenderAttrib
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
CRenderAttrib::CRenderAttrib()
{
	m_ZTest = RD_ZTEST_LESS;
	m_CullMode = RD_CULLMODE_BACKFACE;
	m_BlendMode = RD_BLENDMODE_REPLACE;
	m_RasterMode = RD_RASTERMODE_FILL;
	m_DepthOffset = 0;
	m_Shader = 0;
	m_Scissor = 0;
	m_StencilMask = 0xFF;
	m_StencilOpBack = 0;
	m_StencilOpFront = 0;
	m_StencilTestBack = 0;
	m_StencilTestFront = 0;
	m_bWriteZ = true;
	m_bWriteColor = true;
	m_bStencil = false;
	m_VertexStride = 0;

	MemZero(m_Uniforms, sizeof(m_Uniforms));
	MemZero(m_Textures, sizeof(m_Textures));
	MemZero(m_VertexAttribs, sizeof(m_VertexAttribs));

#ifdef D_CONF_DEBUG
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
void CRenderAttrib::SetStencilTest(ERenderDeviceStencilTest Test, int Ref, int Mask)
{
	SetStencilTestBack(Test, Ref, Mask);
	SetStencilTestFront(Test, Ref, Mask);
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	SetStencilTestBack
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void CRenderAttrib::SetStencilTestBack(ERenderDeviceStencilTest Test, int Ref, int Mask)
{
	m_StencilTestBack = (Test) | (Ref << 4) | (Mask << 12);
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	SetStencilTestFront
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void CRenderAttrib::SetStencilTestFront(ERenderDeviceStencilTest Test, int Ref, int Mask)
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
void NFramework::CRenderAttrib::SetShader(int32 Hash, int32 Variation)
{
	m_Shader = Hash;
	m_ShaderVariation = Variation;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	SetShader
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void NFramework::CRenderAttrib::SetShader(const char *pName, int32 Variation)
{
	SetShader(Hash32(pName), Variation);

#ifdef D_CONF_DEBUG
	m_pShaderName = pName;
#endif
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	SetUniformBuffer
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void NFramework::CRenderAttrib::SetUniformBuffer(int iIndex, CUniformBuffer *pUB)
{
	F_ASSERT2(iIndex >= 0 && iIndex < RD_MAX_UNIFORMBUFFERS, "Index out of range");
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
void CRenderAttrib::SetTexture(int iSlot, CTexture *pTexture)
{
	F_ASSERT(iSlot >= 0 && iSlot < RD_MAX_TEXTURES);
	m_Textures[iSlot] = pTexture;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	SetScissor
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void CRenderAttrib::SetScissor(const ivec2 &Min, const ivec2 &Max)
{
	F_ASSERT(Min.x <= Max.x && Min.y <= Max.y);

	m_Scissor |= Max.y;
	m_Scissor <<= 12;
	m_Scissor |= Max.x;
	m_Scissor <<= 12;
	m_Scissor |= Min.y;
	m_Scissor <<= 12;
	m_Scissor |= Min.x;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	SetScissorDisabled
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void CRenderAttrib::SetScissorDisabled()
{
	m_Scissor = 0;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	ClearTextures
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void CRenderAttrib::ClearTextures()
{
	for (int i = RD_MAX_TEXTURES; i--;)
		m_Textures[i] = 0;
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

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	ClearShaderUniforms
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void CRenderAttrib::ClearShaderUniforms()
{
}

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

namespace NFramework
{
	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	// Class:		SRD_ImplData
	// Description: Implementation specific data for OpenGL device
	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	struct SRD_ImplData
	{
		SRD_ImplData() : m_pLastShader(0x0) { }

		CShaderContext_GL m_ShaderContext;
		CShaderContext_GL::SShader* m_pLastShader;
	};
}

CRenderDevice* CRenderDevice::ms_pPrimaryDeivce = 0x0;

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	CRenderDevice
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
CRenderDevice::CRenderDevice()
{
	m_Stat.Reset();

	m_bAlive = false;
	m_pImplData = new SRD_ImplData;

	if (ms_pPrimaryDeivce == 0x0)
		ms_pPrimaryDeivce = this;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	~CRenderDevice
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
CRenderDevice::~CRenderDevice()
{
	F_SAFEDELETE(m_pImplData);
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	Create
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
bool CRenderDevice::Create(int Flags, int Width, int Height, const char *pName)
{
	glfwOpenWindowHint(GLFW_FSAA_SAMPLES, 0);
	glfwOpenWindowHint(GLFW_OPENGL_VERSION_MAJOR, 3);
	glfwOpenWindowHint(GLFW_OPENGL_VERSION_MINOR, 2);
	glfwOpenWindowHint(GLFW_OPENGL_FORWARD_COMPAT, 0);
	glfwOpenWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_COMPAT_PROFILE);
#ifdef D_CONF_DEBUG
	glfwOpenWindowHint(GLFW_OPENGL_DEBUG_CONTEXT, 1);
#endif

	if (!glfwOpenWindow(Width, Height, 8, 8, 8, 8, 16, 8, (Flags & RD_FLAG_FULLSCREEN) ? GLFW_FULLSCREEN : GLFW_WINDOW))
	{
		F_TRACE("OpenGL: Failed to create render context\n");
		return false;
	}

	m_Width = Width;
	m_Height = Height;
	m_bAlive = true;

	glfwSetWindowTitle(pName);
	glfwSetWindowSizeCallback(::OnContextResize);
	glfwSetWindowCloseCallback(::OnContextDestroy);

	if (glewInit() != GLEW_OK)
	{
		F_TRACE("OpenGL: GLEW initialization failed\n");
		return false;
	}

	RD_CHECKERRORS();

	// Check vendor
	const char *pDevice = (const char *)glGetString(GL_RENDERER);
	const char *pVendor = (const char *)glGetString(GL_VENDOR);

	if (StringFind(pVendor, "NVIDIA") != -1)
		m_Vendor = RD_VENDOR_NVIDIA;
	else if (StringFind(pVendor, "Intel") != -1)
		m_Vendor = RD_VENDOR_INTEL;
	else if (StringFind(pVendor, "ATI") != -1)
		m_Vendor = RD_VENDOR_ATI;
	else
		m_Vendor = RD_VENDOR_OTHER;

	int OpenGLRev;
	int OpenGLMinor;
	int OpenGLMajor;
	
	glfwGetGLVersion(&OpenGLMajor, &OpenGLMinor, &OpenGLRev);

	F_TRACE("Initializing Render Device: %s by %s running OpenGL %i.%i\n", pDevice, pVendor, OpenGLMajor, OpenGLMinor);

	// Initialize OpenGL
	glClearColor(0.0f, 0.0f, 0.0f, 1.0f);
	glClearDepth(1);
	glClearStencil(0);
	
	glDepthMask(1);
	glColorMask(1,1,1,1);
	glStencilMask(~0);

	glReadBuffer(GL_BACK);
	glDrawBuffer(GL_BACK);
	glPixelStorei(GL_PACK_ALIGNMENT, 1);
	glPixelStorei(GL_UNPACK_ALIGNMENT, 1);

	glEnable(GL_DEPTH_TEST);
	glViewport(0, 0, Width, Height);
	
 	ReplicateAttrib(m_Attrib, 0, true);

	RD_CHECKERRORS();

	return true;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	Destroy
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void NFramework::CRenderDevice::Destroy()
{
	glfwCloseWindow();
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	Wait
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void CRenderDevice::Wait()
{
	glFlush();
	glFinish();
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	PageFlip
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void CRenderDevice::PageFlip()
{
	F_SCOPE(CRenderDevice::PageFlip);

	RD_CHECKERRORS();

	glfwSwapBuffers();

	m_Stat.Reset();
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	LoadShaders
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void NFramework::CRenderDevice::LoadShaders(const char *pPath)
{
	m_pImplData->m_ShaderContext.LoadShaders(pPath);
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	ReloadShaders
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void NFramework::CRenderDevice::ReloadShaders()
{
	m_pImplData->m_ShaderContext.ReloadShaders();
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	GetPrimary
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
CRenderDevice* CRenderDevice::GetPrimary()
{
	return ms_pPrimaryDeivce;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	SetColorClear
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void CRenderDevice::SetColorClear(const vec4 &ClearColor)
{
	glClearColor(ClearColor[0], ClearColor[1], ClearColor[2], ClearColor[3]);
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	SetStencilClear
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void NFramework::CRenderDevice::SetStencilClear(int Value)
{
	glClearStencil(Value);
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	Clear
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void CRenderDevice::Clear(int ClearFlags)
{
	int glClearFlags = TranslateClearFlags(ClearFlags);

	bool bScissorSet = m_Attrib.m_Scissor != 0;
	bool bSetDepthMask = (ClearFlags & RD_CLEARFLAG_DEPTH) && !m_Attrib.m_bWriteZ;
	bool bSetColorMask = (ClearFlags & RD_CLEARFLAG_COLOR) && !m_Attrib.m_bWriteColor;

	if (bScissorSet)
		glDisable(GL_SCISSOR_TEST);
	if (bSetDepthMask)
		glDepthMask(1);
	if (bSetColorMask)
		glColorMask(1,1,1,1);

	glClear(glClearFlags);

	if (bScissorSet)
		glEnable(GL_SCISSOR_TEST);
	if (bSetDepthMask)
		glDepthMask(0);
	if (bSetColorMask)
		glColorMask(0,0,0,0);
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	Render
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void CRenderDevice::Render(const CVertexBuffer *pVB, const CRenderAttrib &Attrib, ERenderDevicePrim Prim, int iFirst, int nCount)
{
	glBindBuffer(GL_ARRAY_BUFFER, pVB->m_glVB);

	ReplicateAttrib(Attrib, pVB->m_BaseOffset);

	glDrawArrays(TranslatePrimitive(Prim), iFirst, nCount);

	// Stats
	m_Stat.m_nRenderCalls++;
	if (Prim == RD_PRIM_TRIANGLE)
		m_Stat.m_nTriangles += nCount / 3;
	else if (Prim == RD_PRIM_TRIANGLE_STRIP)
		m_Stat.m_nTriangles += nCount - 2;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	Render
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void CRenderDevice::Render(const CVertexBuffer *pVB, const CIndexBuffer *pIB, const CRenderAttrib &Attrib, int iFirst, int nCount)
{
	glBindBuffer(GL_ARRAY_BUFFER, pVB->m_glVB);
	glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, pIB->m_glIB);

	ReplicateAttrib(Attrib, pVB->m_BaseOffset);

	glDrawElements(pIB->m_glPrimitive, nCount, GL_UNSIGNED_SHORT, (void*)(pIB->m_BaseOffset + iFirst*2));

	// Stats
	m_Stat.m_nRenderCalls++;
	if (pIB->m_glPrimitive == GL_TRIANGLES)
		m_Stat.m_nTriangles += nCount / 3;
	else if (pIB->m_glPrimitive == GL_TRIANGLE_STRIP)
		m_Stat.m_nTriangles += nCount - 2;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	ReplicateAttrib
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void CRenderDevice::ReplicateAttrib(const CRenderAttrib &Attrib, int VertexAttribOffset, bool bForce)
{
	CShaderContext_GL::SShader *pShader = m_pImplData->m_pLastShader;

	if (pShader == 0x0 || m_Attrib.m_Shader != Attrib.m_Shader || m_Attrib.m_ShaderVariation != Attrib.m_ShaderVariation)
	{
		pShader = m_pImplData->m_ShaderContext.GetShader(Attrib.m_Shader, Attrib.m_ShaderVariation);
		m_pImplData->m_pLastShader = pShader;
	}

#ifdef D_CONF_DEBUG
	if (!bForce && !pShader)
	{
		F_TRACE("Shader '%s' was not found\n", Attrib.m_pShaderName);
		F_BREAKPOINT;
	}
#endif

	m_Attrib.m_VertexStride = Attrib.m_VertexStride;

	// Z-Test
	if (m_Attrib.m_ZTest != Attrib.m_ZTest || bForce)
	{
		m_Attrib.m_ZTest = Attrib.m_ZTest;
		ReplicateZTest(m_Attrib.m_ZTest);
	}
	// Cull mode
	if (m_Attrib.m_CullMode != Attrib.m_CullMode || bForce)
	{
		m_Attrib.m_CullMode = Attrib.m_CullMode;
		ReplicateCullMode(m_Attrib.m_CullMode);
	}
	// Blend mode
	if (m_Attrib.m_BlendMode != Attrib.m_BlendMode || bForce)
	{
		m_Attrib.m_BlendMode = Attrib.m_BlendMode;
		ReplicateBlendMode(m_Attrib.m_BlendMode);
	}
	// Raster mode
	if (m_Attrib.m_RasterMode != Attrib.m_RasterMode || bForce)
	{
		m_Attrib.m_RasterMode = Attrib.m_RasterMode;
		ReplicateRasterMode(m_Attrib.m_RasterMode);
	}
	// Depth offset
	if (m_Attrib.m_DepthOffset != Attrib.m_DepthOffset || bForce)
	{
		m_Attrib.m_DepthOffset = Attrib.m_DepthOffset;
		if (m_Attrib.m_DepthOffset)
		{
			glEnable(GL_POLYGON_OFFSET_FILL);
			glPolygonOffset(fp32(m_Attrib.m_DepthOffset >> 4), fp32(m_Attrib.m_DepthOffset & 0xF));
		}
		else
			glDisable(GL_POLYGON_OFFSET_FILL);
	}
	// Z-Write
	if (m_Attrib.m_bWriteZ != Attrib.m_bWriteZ || bForce)
	{
		m_Attrib.m_bWriteZ = Attrib.m_bWriteZ;
		if (m_Attrib.m_bWriteZ)
			glDepthMask(1);
		else
			glDepthMask(0);
	}
	// Color write
	if (m_Attrib.m_bWriteColor != Attrib.m_bWriteColor || bForce)
	{
		m_Attrib.m_bWriteColor = Attrib.m_bWriteColor;
		if (m_Attrib.m_bWriteColor)
			glColorMask(1, 1, 1, 1);
		else
			glColorMask(0, 0, 0, 0);
	}
	// Scissor
	if (m_Attrib.m_Scissor != Attrib.m_Scissor || bForce)
	{
		m_Attrib.m_Scissor = Attrib.m_Scissor;
		if (m_Attrib.m_Scissor)
		{
			int MinX = (m_Attrib.m_Scissor      ) & 0xFFF;
			int MinY = (m_Attrib.m_Scissor >> 12) & 0xFFF;
			int MaxX = (m_Attrib.m_Scissor >> 24) & 0xFFF;
			int MaxY = (m_Attrib.m_Scissor >> 36) & 0xFFF;

			glEnable(GL_SCISSOR_TEST);
			glScissor(MinX, m_Height-MaxY, MaxX-MinX, MaxY-MinY);
		}
		else
			glDisable(GL_SCISSOR_TEST);
	}
	// Stencil
	if (m_Attrib.m_bStencil != Attrib.m_bStencil || bForce)
	{
		m_Attrib.m_bStencil = Attrib.m_bStencil;
		if (m_Attrib.m_bStencil)
			glEnable(GL_STENCIL_TEST);
		else
			glDisable(GL_STENCIL_TEST);
	}
	if (m_Attrib.m_bStencil)
	{
		// Stencil mask
		if (m_Attrib.m_StencilMask != Attrib.m_StencilMask)
		{
			m_Attrib.m_StencilMask = Attrib.m_StencilMask;
			glStencilMask(m_Attrib.m_StencilMask);
		}
		// Stencil test back
		if (m_Attrib.m_StencilTestBack != Attrib.m_StencilTestBack)
		{
			m_Attrib.m_StencilTestBack = Attrib.m_StencilTestBack;

			int Test = (m_Attrib.m_StencilTestBack) & 0x0F;
			int Ref = (m_Attrib.m_StencilTestBack >> 4) & 0xFF;
			int Mask = (m_Attrib.m_StencilTestBack >> 12) & 0xFF;

			Test = TranslateStencilTest(ERenderDeviceStencilTest(Test));

			glStencilFuncSeparate(GL_BACK, Test, Ref, Mask);
		}
		// Stencil test front
		if (m_Attrib.m_StencilTestFront != Attrib.m_StencilTestFront)
		{
			m_Attrib.m_StencilTestFront = Attrib.m_StencilTestFront;

			int Test = (m_Attrib.m_StencilTestFront) & 0x0F;
			int Ref = (m_Attrib.m_StencilTestFront >> 4) & 0xFF;
			int Mask = (m_Attrib.m_StencilTestFront >> 12) & 0xFF;

			Test = TranslateStencilTest(ERenderDeviceStencilTest(Test));

			glStencilFuncSeparate(GL_FRONT, Test, Ref, Mask);
		}
		// Stencil operation back
		if (m_Attrib.m_StencilOpBack != Attrib.m_StencilOpBack)
		{
			m_Attrib.m_StencilOpBack = Attrib.m_StencilOpBack;

			int StencilFail	= (m_Attrib.m_StencilOpBack) & 0xF;
			int ZFail = (m_Attrib.m_StencilOpBack >> 4)  & 0xF;
			int ZPass = (m_Attrib.m_StencilOpBack >> 8)  & 0xF;

			StencilFail = TranslateStencilOp(ERenderDeviceStencilOp(StencilFail));
			ZFail = TranslateStencilOp(ERenderDeviceStencilOp(ZFail));
			ZPass = TranslateStencilOp(ERenderDeviceStencilOp(ZPass));

			glStencilOpSeparate(GL_BACK, StencilFail, ZFail, ZPass);
		}
		// Stencil operation front
		if (m_Attrib.m_StencilOpFront != Attrib.m_StencilOpFront)
		{
			m_Attrib.m_StencilOpFront = Attrib.m_StencilOpFront;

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
	if (pShader)
	{
		if (m_Attrib.m_Shader != Attrib.m_Shader || m_Attrib.m_ShaderVariation != Attrib.m_ShaderVariation || bForce)
		{
			m_Attrib.m_Shader = Attrib.m_Shader;
			m_Attrib.m_ShaderVariation = Attrib.m_ShaderVariation;

			glUseProgram(pShader->m_hShader);
		}
		// Shader attributes
		for (int i = 0; i < RD_MAX_SHADERUNIFORM; i++)
		{
			if (Attrib.m_ShaderUniforms[i].GetType() != CVariant::T_UNASSIGNED)
				//		if (m_Attrib.m_ShaderUniforms[i] != Attrib.m_ShaderUniforms[i])
			{
				m_Attrib.m_ShaderUniforms[i] = Attrib.m_ShaderUniforms[i];
				ReplicateShaderUniform(pShader, i, Attrib.m_ShaderUniforms[i]);
			}
		}
		for (int i = 0; i < RD_MAX_UNIFORMBUFFERS; i++)
		{
			CUniformBuffer *pUB = Attrib.m_Uniforms[i];
			if (pUB)
			{
				RD_CHECKERRORS();
				glBindBufferRange(GL_UNIFORM_BUFFER, i, pUB->m_glUB, pUB->m_BaseOffset, pUB->m_Size);
				RD_CHECKERRORS();
			}
		}
	}
	// Vertex attributes
	for (int i = 0; i < RD_MAX_VERTEXATTRIB; i++)
	{
		m_Attrib.m_VertexAttribs[i] = Attrib.m_VertexAttribs[i];

		if (m_Attrib.m_VertexAttribs[i] > 0)
		{
			uint64 ShaderAttrib = m_Attrib.m_VertexAttribs[i];

			int Offset = (ShaderAttrib) & 0xFFFFFF;
			int nComp = (ShaderAttrib >> 24) & 0xF;
			int Type = (ShaderAttrib >> 28) & 0xF;

			Type = TranslateDataType((ERenderDeviceDataType)Type);
			Offset += VertexAttribOffset;

			glEnableVertexAttribArray(i);
			glVertexAttribPointer(i, nComp, Type, GL_FALSE, m_Attrib.m_VertexStride, (void*)Offset);
		}
		else
			glDisableVertexAttribArray(i);
	}
	// Textures
	for (int i = 0; i < RD_MAX_TEXTURES; i++)
	{
		if (m_Attrib.m_Textures[i] != Attrib.m_Textures[i] || bForce)
		{
			m_Attrib.m_Textures[i] = Attrib.m_Textures[i];

			glActiveTexture(GL_TEXTURE0 + i);

			if (m_Attrib.m_Textures[i])
				glBindTexture(m_Attrib.m_Textures[i]->m_glTarget, m_Attrib.m_Textures[i]->m_glTexture);
			else
				glBindTexture(GL_TEXTURE_2D, 0);
		}
	}

	RD_CHECKERRORS();
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	SetViewport
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void CRenderDevice::SetViewport(const ivec2 &Pos, const ivec2 &Size)
{
	glViewport(Pos.x, m_Height-Pos.y-Size.y, Size.x, Size.y);
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	SetRenderTarget
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void CRenderDevice::SetRenderTarget(const CRenderTarget &Rt)
{
	F_SCOPE(CRenderDevice::SetRenderTarget);

	const uint DrawBuffersConstants[] =
	{
		GL_COLOR_ATTACHMENT0, GL_COLOR_ATTACHMENT1,
		GL_COLOR_ATTACHMENT2, GL_COLOR_ATTACHMENT3,
		GL_COLOR_ATTACHMENT4, GL_COLOR_ATTACHMENT5,
		GL_COLOR_ATTACHMENT6, GL_COLOR_ATTACHMENT7
	};

 	glViewport(0, 0, Rt.GetWidth(), Rt.GetHeight());
	glBindFramebuffer(GL_FRAMEBUFFER, Rt.m_glRenderTarget);
	if (Rt.HasColorTexture())
	{
		glDrawBuffers(Rt.GetNumColorTextures(), DrawBuffersConstants);
		glReadBuffer(GL_COLOR_ATTACHMENT0);
	}
	else
	{
		glDrawBuffer(GL_NONE);
		glReadBuffer(GL_NONE);
	}

	// ATI workaround
	glStencilMask(m_Attrib.m_StencilMask);

	RD_CHECKERRORS();
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	SetMainRenderTarget
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void CRenderDevice::SetMainRenderTarget()
{
	F_SCOPE(CRenderDevice::SetMainRenderTarget);

	glViewport(0, 0, m_Width, m_Height);
	glBindFramebuffer(GL_FRAMEBUFFER, 0);

	glDrawBuffer(GL_BACK);
	glReadBuffer(GL_BACK);

	// ATI workaround
	glStencilMask(m_Attrib.m_StencilMask);

	RD_CHECKERRORS();
}

#ifndef D_CONF_RELEASE
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	RD_CheckErrors
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void NFramework::RD_CheckErrors(const char *pFile, int Line)
{
#ifndef D_CONF_RELEASE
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
			case GL_OUT_OF_MEMORY:							F_TRACE("'GL_OUT_OF_MEMORY'"); break;
			case GL_INVALID_FRAMEBUFFER_OPERATION:			F_TRACE("'GL_INVALID_FRAMEBUFFER_OPERATION'"); break;
			default:										F_TRACE("UNKNOWN ERROR (FIXME)"); break;
		};

		F_TRACE(" catched\n");
		F_BREAKPOINT;
	}
#endif
}
#endif

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	TranslateUsage
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
int CRenderDevice::TranslateUsage(ERenderDeviceUsage VBType)
{
	switch (VBType)
	{
		case RD_USAGE_STATIC: return GL_STATIC_DRAW;
		case RD_USAGE_DYNAMIC: return GL_DYNAMIC_DRAW;
	}

	F_BREAKPOINT;
	return 0;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	TranslateDataType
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

	F_BREAKPOINT;
	return 0;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	TranslateClearFlags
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
// Function:	TranslateStencilOp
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

	F_BREAKPOINT;
	return 0;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	TranslateStencilTest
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

	F_BREAKPOINT;
	return 0;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	TranslateAccessMode
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
int CRenderDevice::TranslateAccessMode(ERenderDeviceMap AccessMode)
{
	switch (AccessMode)
	{
		case RD_MAP_READ: return GL_READ_ONLY;
		case RD_MAP_WRITE: return GL_WRITE_ONLY;
		case RD_MAP_READWRITE: return GL_READ_WRITE;
	}

	F_BREAKPOINT;
	return 0;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	TranslateFmtColor
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
int CRenderDevice::TranslateFmtColor(ERenderDeviceFmtColor FmtColor)
{
	switch (FmtColor)
	{
		case RD_FMT_R8:				return GL_R8;
		case RD_FMT_RGB8:			return GL_RGB8;
		case RD_FMT_RGBA8:			return GL_RGBA8;
		case RD_FMT_RGB10_A2:		return GL_RGB10_A2;
		case RD_FMT_R16F:			return GL_R16F;
		case RD_FMT_R32F:			return GL_R32F;
		case RD_FMT_RGBA16F:		return GL_RGBA16F;
		case RD_FMT_RGBA32F:		return GL_RGBA32F;
	}

	F_BREAKPOINT;
	return 0;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	TranslateFmtDepth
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

	F_BREAKPOINT;
	return 0;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	TranslateTexClamp
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
int CRenderDevice::TranslateTexClamp(ERenderDeviceTexClamp TexClamp)
{
	switch (TexClamp)
	{
		case RD_CLAMP_NONE:	return GL_REPEAT;
		case RD_CLAMP_EDGE:	return GL_CLAMP_TO_EDGE;
	}

	F_BREAKPOINT;
	return 0;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	TranslateTexFilter
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
int CRenderDevice::TranslateTexFilter(ERenderDeviceTexFilter TexFilter)
{
	switch (TexFilter)
	{
		case RD_FILTER_NEAREST:		return GL_NEAREST;
		case RD_FILTER_BILINEAR:	return GL_LINEAR;
		case RD_FILTER_TRILINEAR:	return GL_LINEAR_MIPMAP_LINEAR;
	}

	F_BREAKPOINT;
	return 0;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	TranslateTexture
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
int CRenderDevice::TranslateTexture(ERenderDeviceTexture Tex)
{
	switch (Tex)
	{
		case RD_TEXTURE_2D:			return GL_TEXTURE_2D;
		case RD_TEXTURE_3D:			return GL_TEXTURE_3D;
		case RD_TEXTURE_CUBEMAP:	return GL_TEXTURE_CUBE_MAP;
	}

	F_BREAKPOINT;
	return 0;
}


// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	TranslatePrimitive
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
int CRenderDevice::TranslatePrimitive(ERenderDevicePrim Prim)
{
	switch (Prim)
	{
		case RD_PRIM_LINE:				return GL_LINES;
		case RD_PRIM_TRIANGLE:			return GL_TRIANGLES;
		case RD_PRIM_TRIANGLE_STRIP:	return GL_TRIANGLE_STRIP;
	}

	F_BREAKPOINT;
	return 0;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	OnContextResize
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void NFramework::CRenderDevice::OnContextResize(const ivec2 &Size)
{
	m_Width = Size.x;
	m_Height = Size.y;

	Signal_OnResize(this);
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	OnContextDestroy
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void NFramework::CRenderDevice::OnContextDestroy()
{
	m_bAlive = false;
}
