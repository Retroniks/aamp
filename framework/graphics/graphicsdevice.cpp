// ----------------------------------------------------------------
// File: graphicsdevice.cpp
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#include <glew/glew.h>
#include <glfw/include/GL/glfw.h>

#include <framework/base/log.h>
#include <framework/base/libc.h>
#include <framework/math/mat4.h>
#include "graphicsdevice.h"
#include "framebuffer.h"
#include "shader.h"
#include "image.h"

using namespace NFramework;
using namespace NGraphics;

// Local variables
namespace
{
#ifdef PLATFORM_WINDOWS
	void (__stdcall *g_pfnSetState[2])(GLenum) = { glDisable, glEnable };
#else
	void (*g_pfnSetState[2])(GLenum) = { glDisable, glEnable };
#endif

	CContext g_Context;
}

void NFramework::NGraphics::OnContextResize(int w, int h)
{
	g_Context.m_Width = w;
	g_Context.m_Height = h;
	g_Context.ResizeSignal(g_Context);
}

int NFramework::NGraphics::OnContextDestroy()
{
	g_Context.m_Alive = false;
	return 0;
}

// ----------------------------------------------------------------
// Name:		CreateContext
// Description: None
// ----------------------------------------------------------------
bool NGraphics::CreateContext(const char *pName, int Width, int Height, int ColorBits, int DepthBits, int StencilBits, int Flags /*= 0*/)
{
	return g_Context.Create(pName, Width, Height, ColorBits, DepthBits, StencilBits, Flags);
}

// ----------------------------------------------------------------
// Name:		GetContext
// Description: None
// ----------------------------------------------------------------
CContext& NGraphics::GetContext()
{
	return g_Context;
}

// ----------------------------------------------------------------
// Name:		Create
// Description: None
// ----------------------------------------------------------------
bool NGraphics::CContext::Create(const char *pName, int Width, int Height, int ColorBits, int DepthBits, int StencilBits, int Flags)
{
	m_Alive = true;
	m_Width = Width;
	m_Height = Height;
	m_ColorBufferBits = ColorBits;
	m_DepthBufferBits = DepthBits;
	m_StencilBufferBits = StencilBits;
	m_Fullscreen = (Flags & FLAG_FULLSCREEN) > 0;
	m_Shader = 0;

	//glfwOpenWindowHint(GLFW_WINDOW_NO_RESIZE, true);

	if (!glfwOpenWindow(Width, Height, 8, 8, 8, 8, DepthBits, StencilBits, m_Fullscreen ? GLFW_FULLSCREEN : GLFW_WINDOW))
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

	CLog::Write("Initializing graphics device: %s by %s\n", pDevice, pVendor);

	// Init OpenGL States
	glClearColor(0.0f, 0.0f, 0.0f, 1.0f);
	glClearDepth(1);
	glClearStencil(0);

	glColorMask(1,1,1,1);
	glDepthMask(1);
	glStencilMask(~0);

	glHint(GL_PERSPECTIVE_CORRECTION_HINT, GL_NICEST);
	glPolygonMode(GL_FRONT_AND_BACK, GL_FILL);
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
	glActiveTexture(GL_TEXTURE0);
	glClientActiveTexture(GL_TEXTURE0);
	glEnableClientState(GL_VERTEX_ARRAY);

	glViewport(0, 0, Width, Height);

	CheckError();

	return true;
}

// ----------------------------------------------------------------
// Name:		Destroy
// Description: None
// ----------------------------------------------------------------
bool NGraphics::CContext::Destroy()
{
	m_Alive = false;
	return true;
}

// ----------------------------------------------------------------
// Name:		SwapBuffers
// Description: None
// ----------------------------------------------------------------
void NGraphics::CContext::SwapBuffers()
{
	glfwSwapBuffers();
}

// ----------------------------------------------------------------
// Name:		Capture
// Description: None
// ----------------------------------------------------------------
void NGraphics::CContext::Capture(CImage &Image)
{
	Image.Create(CImage::FORMAT_RGB8, m_Width, m_Height);

	glReadPixels(0, 0, m_Width, m_Height, GL_RGB, GL_UNSIGNED_BYTE, Image.GetPointer());
}

///////////////////////////////////////////////////////////////////

// ----------------------------------------------------------------
// Name:		Finish
// Description: None
// ----------------------------------------------------------------
void NGraphics::Finish()
{
	glFinish();
}

// ----------------------------------------------------------------
// Name:		Flush
// Description: None
// ----------------------------------------------------------------
void NGraphics::Flush()
{
	glFlush();
}

#ifdef CONF_DEBUG
// ----------------------------------------------------------------
// Name:		CheckErrorImpl
// Description: None
// ----------------------------------------------------------------
bool NGraphics::CheckErrorImpl(const char *pFile, int Line)
{
	int Error;

	while ((Error = glGetError()) != GL_NO_ERROR)
	{
		CLog::Write("%s", pFile);
		CLog::Write(" (%i) : OpenGL error ", Line);

		switch (Error)
		{
			case GL_INVALID_ENUM:							CLog::Write("'GL_INVALID_ENUM'"); break;
			case GL_INVALID_VALUE:							CLog::Write("'GL_INVALID_VALUE'"); break;
			case GL_INVALID_OPERATION:						CLog::Write("'GL_INVALID_OPERATION'"); break;
			case GL_STACK_OVERFLOW:							CLog::Write("'GL_STACK_OVERFLOW'"); break;
			case GL_STACK_UNDERFLOW:						CLog::Write("'GL_STACK_UNDERFLOW'"); break;
			case GL_OUT_OF_MEMORY:							CLog::Write("'GL_OUT_OF_MEMORY'"); break;
			case GL_INVALID_FRAMEBUFFER_OPERATION_EXT:		CLog::Write("'GL_INVALID_FRAMEBUFFER_OPERATION_EXT'"); break;
			default:										CLog::Write("UNKNOWN ERROR (FIXME)"); break;
		};

		CLog::Write(" catched\n");
	}

	return true;
}
#endif

// ----------------------------------------------------------------
// Name:		IsVendor
// Description: None
// ----------------------------------------------------------------
bool NGraphics::IsVendor(EVendor Vendor)
{
	return g_Context.GetVendor() == Vendor;
}

// ----------------------------------------------------------------
// Name:		GetModelviewMatrix
// Description: None
// ----------------------------------------------------------------
void NGraphics::GetModelviewMatrix(fp32 *pMatrix)
{
	glGetFloatv(GL_MODELVIEW_MATRIX, pMatrix);
}

// ----------------------------------------------------------------
// Name:		GetProjectionMatrix
// Description: None
// ----------------------------------------------------------------
void NGraphics::GetProjectionMatrix(fp32 *pMatrix)
{
	glGetFloatv(GL_PROJECTION_MATRIX, pMatrix);
}

// ----------------------------------------------------------------
// Name:		MultPerspectiveProjection
// Description: None
// ----------------------------------------------------------------
void NGraphics::MultPerspectiveProjection(fp32 FOV, fp32 NearClip, fp32 FarClip)
{
	MultPerspectiveProjection(FOV, NearClip, FarClip, GetContext().GetAspectRatio());
}

// ----------------------------------------------------------------
// Name:		MultPerspectiveProjection
// Description: None
// ----------------------------------------------------------------
void NGraphics::MultPerspectiveProjection(fp32 FOV, fp32 NearClip, fp32 FarClip, fp32 AspectRatio)
{
	gluPerspective(FOV, AspectRatio, NearClip, FarClip);
}

// ----------------------------------------------------------------
// Name:		MultInfPerspectiveProjection
// Description: None
// ----------------------------------------------------------------
void NGraphics::MultInfPerspectiveProjection(fp32 FOV, fp32 NearClip)
{
	MultInfPerspectiveProjection(FOV, NearClip, GetContext().GetInvAspectRatio());
}

// ----------------------------------------------------------------
// Name:		MultInfPerspectiveProjection
// Description: None
// ----------------------------------------------------------------
void NGraphics::MultInfPerspectiveProjection(fp32 FOV, fp32 NearClip, fp32 InvAspectRatio)
{
	fp32 f = 1.0f / Tan(FOV * Pi / (180 * 2));

	fp32 InfProjectionMatrix[4][4] =
	{
		(1.0f / Tan(Pi / 4.0f)) / (4.0f / 3.0f), 0, 0, 0,
		0, 1.0f / Tan(Pi / 4.0f), 0, 0,
		0, 0, -1, -1,
		0, 0, -2, 0
	};

	InfProjectionMatrix[3][2] = -NearClip;
	InfProjectionMatrix[0][0] = f * InvAspectRatio;
	InfProjectionMatrix[1][1] = f;

	glMultMatrixf(&InfProjectionMatrix[0][0]);
}

// ----------------------------------------------------------------
// Name:		MultOrthoProjection
// Description: None
// ----------------------------------------------------------------
void NGraphics::MultOrthoProjection(fp32 left, fp32 right, fp32 bottom, fp32 top, fp32 near, fp32 far)
{
	glOrtho(left, right, bottom, top, near, far);
	CheckError();
}

// ----------------------------------------------------------------
// Name:		QuickLoadPerspectiveProjection
// Description: None
// ----------------------------------------------------------------
void NGraphics::QuickLoadPerspectiveProjection(fp32 FOV, fp32 NearClip, fp32 FarClip)
{
	glMatrixMode(GL_PROJECTION);
	glLoadIdentity();
	MultPerspectiveProjection(FOV, NearClip, FarClip, GetContext().GetAspectRatio());
	glMatrixMode(GL_MODELVIEW);
}

// ----------------------------------------------------------------
// Name:		QuickLoadPerspectiveProjection
// Description: None
// ----------------------------------------------------------------
void NGraphics::QuickLoadPerspectiveProjection(fp32 FOV, fp32 NearClip, fp32 FarClip, fp32 AspectRatio)
{
	glMatrixMode(GL_PROJECTION);
	glLoadIdentity();
	MultPerspectiveProjection(FOV, NearClip, FarClip, AspectRatio);
	glMatrixMode(GL_MODELVIEW);
}

// ----------------------------------------------------------------
// Name:		QuickLoadInfPerspectiveProjection
// Description: None
// ----------------------------------------------------------------
void NGraphics::QuickLoadInfPerspectiveProjection(fp32 FOV, fp32 NearClip)
{
	glMatrixMode(GL_PROJECTION);
	glLoadIdentity();
	MultInfPerspectiveProjection(FOV, NearClip);
	glMatrixMode(GL_MODELVIEW);
}

// ----------------------------------------------------------------
// Name:		QuickLoadOrthoProjection
// Description: None
// ----------------------------------------------------------------
void NGraphics::QuickLoadOrthoProjection(fp32 near, fp32 far)
{
	glMatrixMode(GL_PROJECTION);
	glLoadIdentity();
	MultOrthoProjection(0, GetContext().GetWidth(), GetContext().GetHeight(), 0, near, far);
	glMatrixMode(GL_MODELVIEW);
}

// ----------------------------------------------------------------
// Name:		QuickLoadOrthoProjection
// Description: None
// ----------------------------------------------------------------
void NGraphics::QuickLoadOrthoProjection(fp32 left, fp32 right, fp32 bottom, fp32 top, fp32 near, fp32 far)
{
	glMatrixMode(GL_PROJECTION);
	glLoadIdentity();
	MultOrthoProjection(left, right, bottom, top, near, far);
	glMatrixMode(GL_MODELVIEW);
}

// ----------------------------------------------------------------
// Name:		QuickLoadPickMatrix
// Description: None
// ----------------------------------------------------------------
void NGraphics::QuickLoadPickMatrix(int x, int y, int w, int h)
{
	fp32 ProjMatrix[16];
	int Viewport[4];

	glGetFloatv(GL_PROJECTION_MATRIX, ProjMatrix);
	glGetIntegerv(GL_VIEWPORT, Viewport);

	glMatrixMode(GL_PROJECTION);	
	glLoadIdentity();
	gluPickMatrix(x, Viewport[3] - y, w, h, Viewport);
	glMultMatrixf(ProjMatrix);
	glMatrixMode(GL_MODELVIEW);
}

/*
// ----------------------------------------------------------------
// Name:		DrawBillboard
// Description: None
// ----------------------------------------------------------------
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

void NGraphics::Clear(int Buffers)									{ glClear(Buffers); }

void NGraphics::ResetModelViewMatrix()								{ glLoadIdentity(); }

void NGraphics::PushTransform()										{ glPushMatrix(); }
void NGraphics::PushProjection()									{ glMatrixMode(GL_PROJECTION); glPushMatrix(); glMatrixMode(GL_MODELVIEW); }
void NGraphics::PopTransform()										{ glPopMatrix(); }
void NGraphics::PopProjection()										{ glMatrixMode(GL_PROJECTION); glPopMatrix(); glMatrixMode(GL_MODELVIEW); }

void NGraphics::SetViewport(int x, int y, int w, int h)				{ glViewport(x, y, w, h); }
void NGraphics::RestoreViewport()									{ glViewport(0, 0, GetContext().GetWidth(), GetContext().GetHeight()); }

void NGraphics::SetColorWrite(bool b)								{ glColorMask(b, b, b, b); }
void NGraphics::SetClearColor(fp32 a, fp32 b, fp32 c, fp32 d)		{ glClearColor(a, b, c, d); }

void NGraphics::SetAlphaTest(bool b)								{ g_pfnSetState[b](GL_ALPHA_TEST); }
void NGraphics::SetAlphaFunc(EAlphaFunc Func, fp32 Ref)				{ glAlphaFunc(Func, Ref); }
void NGraphics::SetDepthTest(bool b)								{ g_pfnSetState[b](GL_DEPTH_TEST); }
void NGraphics::SetDepthWrite(bool b)								{ glDepthMask(b); }
void NGraphics::SetDepthFunc(EDepthFunc Func)						{ glDepthFunc(Func); }

void NGraphics::SetClearStencil(int s)								{ glClearStencil(s); }
void NGraphics::SetStencilTest(bool b)								{ g_pfnSetState[b](GL_STENCIL_TEST); }
void NGraphics::SetStencilMask(int m)								{ glStencilMask(m); }
void NGraphics::SetStencilOp(EStencilOp Fail, EStencilOp ZFail, EStencilOp ZPass)		{ glStencilOp(Fail, ZFail, ZPass); }
void NGraphics::SetStencilOpBack(EStencilOp Fail, EStencilOp ZFail, EStencilOp ZPass)	{ glStencilOpSeparate(GL_BACK, Fail, ZFail, ZPass); }
void NGraphics::SetStencilOpFront(EStencilOp Fail, EStencilOp ZFail, EStencilOp ZPass)	{ glStencilOpSeparate(GL_FRONT, Fail, ZFail, ZPass); }
void NGraphics::SetStencilFunc(EStencilFunc Func, int Ref, int Mask)			{ glStencilFunc(Func, Ref, Mask); }
void NGraphics::SetStencilFunc(EStencilFunc FrontFunc, EStencilFunc BackFunc, int Ref, int Mask) { glStencilFuncSeparate(FrontFunc, BackFunc, Ref, Mask); }

void NGraphics::SetTextureUnit(int i)								{ glActiveTextureARB(GL_TEXTURE0 + i); }

void NGraphics::PushStates()										{ glPushAttrib(GL_ALL_ATTRIB_BITS); }
void NGraphics::PopStates()											{ glPopAttrib(); }

void NGraphics::EnableBlend(EBlendFunc s, EBlendFunc d)				{ glEnable(GL_BLEND); glBlendFunc(s, d); }
void NGraphics::DisableBlend()										{ glDisable(GL_BLEND); }

void NGraphics::SetPointSize(fp32 Size)								{ glPointSize(Size); }
void NGraphics::SetLineWidth(fp32 Size)								{ glLineWidth(Size); }
void NGraphics::SetPolygonMode(EPolygonMode Mode)					{ glPolygonMode(GL_FRONT_AND_BACK, Mode); }

void NGraphics::EnablePolygonOffset(float Factor, float Unit)		{ glPolygonOffset(Factor, Unit); glEnable(GL_POLYGON_OFFSET_FILL); }
void NGraphics::DisablePolygonOffset()								{ glDisable(GL_POLYGON_OFFSET_FILL); }

void NGraphics::EnableScissorTest(int x0, int y0, int x1, int y1)	{ glEnable(GL_SCISSOR_TEST); glScissor(x0, GetContext().GetHeight()-y1, x1-x0, y1-y0); }
void NGraphics::DisableScissorTest()								{ glDisable(GL_SCISSOR_TEST); }

void NGraphics::EnableLineStipple(int Factor, uint16 Pattern)		{ glEnable(GL_LINE_STIPPLE); glLineStipple(Factor, Pattern); }
void NGraphics::DisableLineStipple()								{ glDisable(GL_LINE_STIPPLE); }

void NGraphics::BeginSelection(uint BufferSize, uint *pBuffer)		{ glSelectBuffer(BufferSize, pBuffer); glRenderMode(GL_SELECT); glPushName(0); }
int  NGraphics::EndSelection()										{ glPopName(); return glRenderMode(GL_RENDER); }
void NGraphics::LoadName(int n)										{ glLoadName(n); }

// ----------------------------------------------------------------
// Name:		SetShader
// Description: None
// ----------------------------------------------------------------
void NFramework::NGraphics::SetShader(CShader &Shader)
{
	SetShader(&Shader);
}

// ----------------------------------------------------------------
// Name:		SetShader
// Description: None
// ----------------------------------------------------------------
void NFramework::NGraphics::SetShader(CShader *pShader)
{
	int Handle = pShader != 0x0 ? pShader->GetProgramHandle() : 0;

	GetContext().SetShader(Handle);
	glUseProgramObjectARB(Handle);
}

// ----------------------------------------------------------------
// Name:		SetShaderConstant
// Description: None
// ----------------------------------------------------------------
void NFramework::NGraphics::SetShaderConstant(const char *pName, int Value, int Count)
{
	int Location = glGetUniformLocationARB(GetContext().GetShader(), pName);
	//Assert(Location != -1);
	glUniform1iv(Location, Count, &Value);
}

// ----------------------------------------------------------------
// Name:		SetShaderConstant
// Description: None
// ----------------------------------------------------------------
void NFramework::NGraphics::SetShaderConstant(const char *pName, fp32 Value, int Count)
{
	int Location = glGetUniformLocationARB(GetContext().GetShader(), pName);
	//Assert(Location != -1);
	glUniform1fv(Location, Count, &Value);
}

// ----------------------------------------------------------------
// Name:		SetShaderConstant
// Description: None
// ----------------------------------------------------------------
void NFramework::NGraphics::SetShaderConstant(const char *pName, const vec2 &Value, int Count)
{
	int Location = glGetUniformLocationARB(GetContext().GetShader(), pName);
	//Assert(Location != -1);
	glUniform2fv(Location, Count, &Value.x);
}

// ----------------------------------------------------------------
// Name:		SetShaderConstant
// Description: None
// ----------------------------------------------------------------
void NFramework::NGraphics::SetShaderConstant(const char *pName, const vec3 &Value, int Count)
{
	int Location = glGetUniformLocationARB(GetContext().GetShader(), pName);
	//Assert(Location != -1);
	glUniform3fvARB(Location, Count, &Value.x);
}

// ----------------------------------------------------------------
// Name:		SetShaderConstant
// Description: None
// ----------------------------------------------------------------
void NFramework::NGraphics::SetShaderConstant(const char *pName, const vec4 &Value, int Count)
{
	int Location = glGetUniformLocationARB(GetContext().GetShader(), pName);
	//Assert(Location != -1);
	glUniform4fvARB(Location, Count, &Value.x);
}

// ----------------------------------------------------------------
// Name:		SetShaderConstant
// Description: None
// ----------------------------------------------------------------
void NFramework::NGraphics::SetShaderConstant(const char *pName, const ivec2 &Value, int Count)
{
	int Location = glGetUniformLocationARB(GetContext().GetShader(), pName);
	//Assert(Location != -1);
	glUniform2ivARB(Location, Count, &Value.x);
}

// ----------------------------------------------------------------
// Name:		SetShaderConstant
// Description: None
// ----------------------------------------------------------------
void NFramework::NGraphics::SetShaderConstant(const char *pName, const ivec3 &Value, int Count)
{
	int Location = glGetUniformLocationARB(GetContext().GetShader(), pName);
	//Assert(Location != -1);
	glUniform3ivARB(Location, Count, &Value.x);
}

// ----------------------------------------------------------------
// Name:		SetShaderConstant
// Description: None
// ----------------------------------------------------------------
void NFramework::NGraphics::SetShaderConstant(const char *pName, const ivec4 &Value, int Count)
{
	int Location = glGetUniformLocationARB(GetContext().GetShader(), pName);
	//Assert(Location != -1);
	glUniform4ivARB(Location, Count, &Value.x);
}

// ----------------------------------------------------------------
// Name:		SetShaderConstant
// Description: None
// ----------------------------------------------------------------
void NFramework::NGraphics::SetShaderConstant(const char *pName, const mat4 &Value, int Count)
{
	int Location = glGetUniformLocationARB(GetContext().GetShader(), pName);
	//Assert(Location != -1);
	glUniformMatrix4fvARB(Location, Count, false, Value.GetPointer());
}

// ----------------------------------------------------------------
// Name:		DrawVertexArray
// Description: None
// ----------------------------------------------------------------
void NFramework::NGraphics::DrawVertexArray(EPrimitive Primitive, const void *pVertexArray, int VertexSize, int Count, int Stride, EType Type)
{
	glVertexPointer(VertexSize, Type, Stride, pVertexArray);
	glDrawArrays(Primitive, 0, Count);
}

// ----------------------------------------------------------------
// Name:		DrawIndexedVertexArray
// Description: None
// ----------------------------------------------------------------
void NFramework::NGraphics::DrawIndexedVertexArray(EPrimitive Primitive, const uint16 *pIndexBuffer, uint16 IndexCount, const void *pVertexArray, int VertexSize, int Stride, EType Type)
{
	glVertexPointer(VertexSize, Type, Stride, pVertexArray);
	glDrawElements(Primitive, IndexCount, GL_UNSIGNED_SHORT, pIndexBuffer);
}

// ----------------------------------------------------------------
// Name:		GetVertexAttributeHandle
// Description: None
// ----------------------------------------------------------------
int NFramework::NGraphics::GetVertexAttributeHandle(const char *pName)
{
	return glGetAttribLocation(GetContext().GetShader(), pName);
}

// ----------------------------------------------------------------
// Name:		EnableVertexAttribArray
// Description: None
// ----------------------------------------------------------------
void NFramework::NGraphics::EnableVertexAttribArray(int Id)
{
	if (Id == -1)
		return;

	glEnableVertexAttribArray(Id);
}

// ----------------------------------------------------------------
// Name:		DisableVertexAttribArray
// Description: None
// ----------------------------------------------------------------
void NFramework::NGraphics::DisableVertexAttribArray(int Id)
{
	if (Id == -1)
		return;

	glDisableVertexAttribArray(Id);
}

// ----------------------------------------------------------------
// Name:		SetVertexAttribArray
// Description: None
// ----------------------------------------------------------------
void NFramework::NGraphics::SetVertexAttribArray(int Id, const void *pAttribArray, int Size, int Stride, EType Type)
{
	if (Id != -1)
		glVertexAttribPointer(Id, Size, Type, GL_FALSE, Stride, pAttribArray);
}

// ----------------------------------------------------------------
// Name:		SetFramebuffer
// Description: None
// ----------------------------------------------------------------
void NFramework::NGraphics::SetFramebuffer(const CFramebuffer &f)
{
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

// ----------------------------------------------------------------
// Name:		SetMainFramebuffer
// Description: None
// ----------------------------------------------------------------
void NFramework::NGraphics::SetMainFramebuffer()
{
	glViewport(0, 0, GetContext().GetWidth(), GetContext().GetHeight());
	glBindFramebufferEXT(GL_FRAMEBUFFER_EXT, 0);

	glDrawBuffer(GL_BACK);
	glReadBuffer(GL_BACK);

	CheckError();
}

// ----------------------------------------------------------------
// Name:		SetCullFace
// Description: None
// ----------------------------------------------------------------
void NFramework::NGraphics::SetCullFace(ECullFace Cull)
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

// ----------------------------------------------------------------
// Name:		LoadModelViewMatrix
// Description: None
// ----------------------------------------------------------------
void NFramework::NGraphics::LoadModelViewMatrix(const mat4 &m)
{
	glLoadMatrixf(m.GetPointer());
}

// ----------------------------------------------------------------
// Name:		MultModelViewMatrix
// Description: None
// ----------------------------------------------------------------
void NFramework::NGraphics::MultModelViewMatrix(const mat4 &m)
{
	glMultMatrixf(m.GetPointer());
}

// ----------------------------------------------------------------
// Name:		LoadProjectionMatrix
// Description: None
// ----------------------------------------------------------------
void NFramework::NGraphics::LoadProjectionMatrix(const mat4 &m)
{
	glMatrixMode(GL_PROJECTION);
	glLoadMatrixf(m.GetPointer());
	glMatrixMode(GL_MODELVIEW);
}
