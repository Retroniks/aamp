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
using namespace NGraphicsKit;

struct SDebuggerEntry
{
	uint32	m_Id;
	uint8	m_Operation;
};

struct SDebuggerData
{
	SDebuggerData()			{ Reset(); }
	~SDebuggerData()		{ }

	void Reset()
	{
		m_NumDrawCalls = 0;
		m_Entries.Clear();
	}

	bool					m_Enabled;
	int32					m_NumDrawCalls;
	TArray<SDebuggerEntry>	m_Entries;
};

static SDebuggerData	g_DebuggerData;
static CDisplayContext	g_Context;


// ----------------------------------------------------------------
// Name:		OnContextResize
// Description: None
// ----------------------------------------------------------------
void NFramework::NGraphicsKit::OnContextResize(int w, int h)
{
	g_Context.m_Width = w;
	g_Context.m_Height = h;
	g_Context.ResizeSignal(g_Context);
}

// ----------------------------------------------------------------
// Name:		OnContextDestroy
// Description: None
// ----------------------------------------------------------------
int NFramework::NGraphicsKit::OnContextDestroy()
{
	g_Context.m_Alive = false;
	return 0;
}

// ----------------------------------------------------------------
// Name:		CreateContext
// Description: None
// ----------------------------------------------------------------
bool NGraphicsKit::CreateContext(const char *pName, int Width, int Height, int ColorBits, int DepthBits, int StencilBits, int Flags /*= 0*/)
{
	return g_Context.Create(pName, Width, Height, ColorBits, DepthBits, StencilBits, Flags);
}

// ----------------------------------------------------------------
// Name:		GetContext
// Description: None
// ----------------------------------------------------------------
CDisplayContext& NGraphicsKit::GetContext()
{
	return g_Context;
}

// ----------------------------------------------------------------
// Name:		Create
// Description: None
// ----------------------------------------------------------------
bool NGraphicsKit::CDisplayContext::Create(const char *pName, int Width, int Height, int ColorBits, int DepthBits, int StencilBits, int Flags)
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
bool NGraphicsKit::CDisplayContext::Destroy()
{
	m_Alive = false;
	return true;
}

// ----------------------------------------------------------------
// Name:		SwapBuffers
// Description: None
// ----------------------------------------------------------------
void NGraphicsKit::CDisplayContext::SwapBuffers()
{
	glfwSwapBuffers();

	g_DebuggerData.m_NumDrawCalls = 0;
}

// ----------------------------------------------------------------
// Name:		Capture
// Description: None
// ----------------------------------------------------------------
void NGraphicsKit::CDisplayContext::Capture(CImage &Image)
{
	Image.Create(CImage::FORMAT_RGB8, m_Width, m_Height);

	glReadPixels(0, 0, m_Width, m_Height, GL_RGB, GL_UNSIGNED_BYTE, Image.GetPointer());
}

///////////////////////////////////////////////////////////////////

// ----------------------------------------------------------------
// Name:		Finish
// Description: None
// ----------------------------------------------------------------
void NGraphicsKit::Finish()
{
	glFinish();
}

// ----------------------------------------------------------------
// Name:		Flush
// Description: None
// ----------------------------------------------------------------
void NGraphicsKit::Flush()
{
	glFlush();
}

#ifndef CONF_RELEASE
// ----------------------------------------------------------------
// Name:		CheckErrorImpl
// Description: None
// ----------------------------------------------------------------
bool NGraphicsKit::CheckErrorImpl(const char *pFile, int Line)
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
bool NGraphicsKit::IsVendor(EVendor Vendor)
{
	return g_Context.GetVendor() == Vendor;
}

// ----------------------------------------------------------------
// Name:		GetModelviewMatrix
// Description: None
// ----------------------------------------------------------------
void NGraphicsKit::GetModelviewMatrix(fp32 *pMatrix)
{
	glGetFloatv(GL_MODELVIEW_MATRIX, pMatrix);
}

// ----------------------------------------------------------------
// Name:		GetProjectionMatrix
// Description: None
// ----------------------------------------------------------------
void NGraphicsKit::GetProjectionMatrix(fp32 *pMatrix)
{
	glGetFloatv(GL_PROJECTION_MATRIX, pMatrix);
}

// ----------------------------------------------------------------
// Name:		MultPerspectiveProjection
// Description: None
// ----------------------------------------------------------------
void NGraphicsKit::MultPerspectiveProjection(fp32 FOV, fp32 NearClip, fp32 FarClip)
{
	MultPerspectiveProjection(FOV, NearClip, FarClip, GetContext().GetAspectRatio());
}

// ----------------------------------------------------------------
// Name:		MultPerspectiveProjection
// Description: None
// ----------------------------------------------------------------
void NGraphicsKit::MultPerspectiveProjection(fp32 FOV, fp32 NearClip, fp32 FarClip, fp32 AspectRatio)
{
	gluPerspective(FOV, AspectRatio, NearClip, FarClip);
}

// ----------------------------------------------------------------
// Name:		MultInfPerspectiveProjection
// Description: None
// ----------------------------------------------------------------
void NGraphicsKit::MultInfPerspectiveProjection(fp32 FOV, fp32 NearClip)
{
	MultInfPerspectiveProjection(FOV, NearClip, GetContext().GetInvAspectRatio());
}

// ----------------------------------------------------------------
// Name:		MultInfPerspectiveProjection
// Description: None
// ----------------------------------------------------------------
void NGraphicsKit::MultInfPerspectiveProjection(fp32 FOV, fp32 NearClip, fp32 InvAspectRatio)
{
	fp32 f = 1.0f / Tan(FOV * FW_PI / (180 * 2));

	fp32 InfProjectionMatrix[4][4] =
	{
		(1.0f / Tan(FW_PI / 4.0f)) / (4.0f / 3.0f), 0, 0, 0,
		0, 1.0f / Tan(FW_PI / 4.0f), 0, 0,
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
void NGraphicsKit::MultOrthoProjection(fp32 left, fp32 right, fp32 bottom, fp32 top, fp32 near, fp32 far)
{
	glOrtho(left, right, bottom, top, near, far);
	CheckError();
}

// ----------------------------------------------------------------
// Name:		QuickLoadPerspectiveProjection
// Description: None
// ----------------------------------------------------------------
void NGraphicsKit::QuickLoadPerspectiveProjection(fp32 FOV, fp32 NearClip, fp32 FarClip)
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
void NGraphicsKit::QuickLoadPerspectiveProjection(fp32 FOV, fp32 NearClip, fp32 FarClip, fp32 AspectRatio)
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
void NGraphicsKit::QuickLoadInfPerspectiveProjection(fp32 FOV, fp32 NearClip)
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
void NGraphicsKit::QuickLoadOrthoProjection(fp32 near, fp32 far)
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
void NGraphicsKit::QuickLoadOrthoProjection(fp32 left, fp32 right, fp32 bottom, fp32 top, fp32 near, fp32 far)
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
void NGraphicsKit::QuickLoadPickMatrix(int x, int y, int w, int h)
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

void NGraphicsKit::Clear(int Buffers)									{ glClear(Buffers); }

void NGraphicsKit::ResetModelViewMatrix()								{ glLoadIdentity(); }

void NGraphicsKit::PushTransform()										{ glPushMatrix(); }
void NGraphicsKit::PushProjection()									{ glMatrixMode(GL_PROJECTION); glPushMatrix(); glMatrixMode(GL_MODELVIEW); }
void NGraphicsKit::PopTransform()										{ glPopMatrix(); }
void NGraphicsKit::PopProjection()										{ glMatrixMode(GL_PROJECTION); glPopMatrix(); glMatrixMode(GL_MODELVIEW); }

void NGraphicsKit::SetViewport(int x, int y, int w, int h)				{ glViewport(x, y, w, h); }
void NGraphicsKit::RestoreViewport()									{ glViewport(0, 0, GetContext().GetWidth(), GetContext().GetHeight()); }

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

void NGraphicsKit::SetTextureUnit(int i)								{ glActiveTextureARB(GL_TEXTURE0 + i); }

void NGraphicsKit::PushStates()											{ glPushAttrib(GL_ALL_ATTRIB_BITS); }
void NGraphicsKit::PopStates()											{ glPopAttrib(); }

void NGraphicsKit::EnableBlend(EBlendFunc s, EBlendFunc d)				{ glEnable(GL_BLEND); glBlendFunc(s, d); }
void NGraphicsKit::DisableBlend()										{ glDisable(GL_BLEND); }

void NGraphicsKit::SetPointSize(fp32 Size)								{ glPointSize(Size); }
void NGraphicsKit::SetLineWidth(fp32 Size)								{ glLineWidth(Size); }
void NGraphicsKit::SetPolygonMode(EPolygonMode Mode)					{ glPolygonMode(GL_FRONT_AND_BACK, Mode); }

void NGraphicsKit::EnablePolygonOffset(float Factor, float Unit)		{ glPolygonOffset(Factor, Unit); glEnable(GL_POLYGON_OFFSET_FILL); }
void NGraphicsKit::DisablePolygonOffset()								{ glDisable(GL_POLYGON_OFFSET_FILL); }

void NGraphicsKit::EnableScissorTest(int x0, int y0, int x1, int y1)	{ glEnable(GL_SCISSOR_TEST); glScissor(x0, GetContext().GetHeight()-y1, x1-x0, y1-y0); }
void NGraphicsKit::DisableScissorTest()								{ glDisable(GL_SCISSOR_TEST); }

void NGraphicsKit::EnableLineStipple(int Factor, uint16 Pattern)		{ glEnable(GL_LINE_STIPPLE); glLineStipple(Factor, Pattern); }
void NGraphicsKit::DisableLineStipple()								{ glDisable(GL_LINE_STIPPLE); }

void NGraphicsKit::BeginSelection(uint BufferSize, uint *pBuffer)		{ glSelectBuffer(BufferSize, pBuffer); glRenderMode(GL_SELECT); glPushName(0); }
int  NGraphicsKit::EndSelection()										{ glPopName(); return glRenderMode(GL_RENDER); }
void NGraphicsKit::LoadName(int n)										{ glLoadName(n); }

// ----------------------------------------------------------------
// Name:		SetShader
// Description: None
// ----------------------------------------------------------------
void NFramework::NGraphicsKit::SetShader(CShader &Shader)
{
	SetShader(&Shader);
}

// ----------------------------------------------------------------
// Name:		SetShader
// Description: None
// ----------------------------------------------------------------
void NFramework::NGraphicsKit::SetShader(CShader *pShader)
{
	int Handle = pShader != 0x0 ? pShader->GetProgramHandle() : 0;

	GetContext().SetShader(Handle);
	glUseProgramObjectARB(Handle);
}

// ----------------------------------------------------------------
// Name:		SetShaderConstant
// Description: None
// ----------------------------------------------------------------
void NFramework::NGraphicsKit::SetShaderConstant(const char *pName, int Value, int Count)
{
	int Location = glGetUniformLocationARB(GetContext().GetShader(), pName);
	//Assert(Location != -1);
	glUniform1iv(Location, Count, &Value);
}

// ----------------------------------------------------------------
// Name:		SetShaderConstant
// Description: None
// ----------------------------------------------------------------
void NFramework::NGraphicsKit::SetShaderConstant(const char *pName, fp32 Value, int Count)
{
	int Location = glGetUniformLocationARB(GetContext().GetShader(), pName);
	//Assert(Location != -1);
	glUniform1fv(Location, Count, &Value);
}

// ----------------------------------------------------------------
// Name:		SetShaderConstant
// Description: None
// ----------------------------------------------------------------
void NFramework::NGraphicsKit::SetShaderConstant(const char *pName, const vec2 &Value, int Count)
{
	int Location = glGetUniformLocationARB(GetContext().GetShader(), pName);
	//Assert(Location != -1);
	glUniform2fv(Location, Count, &Value.x);
}

// ----------------------------------------------------------------
// Name:		SetShaderConstant
// Description: None
// ----------------------------------------------------------------
void NFramework::NGraphicsKit::SetShaderConstant(const char *pName, const vec3 &Value, int Count)
{
	int Location = glGetUniformLocationARB(GetContext().GetShader(), pName);
	//Assert(Location != -1);
	glUniform3fvARB(Location, Count, &Value.x);
}

// ----------------------------------------------------------------
// Name:		SetShaderConstant
// Description: None
// ----------------------------------------------------------------
void NFramework::NGraphicsKit::SetShaderConstant(const char *pName, const vec4 &Value, int Count)
{
	int Location = glGetUniformLocationARB(GetContext().GetShader(), pName);
	//Assert(Location != -1);
	glUniform4fvARB(Location, Count, &Value.x);
}

// ----------------------------------------------------------------
// Name:		SetShaderConstant
// Description: None
// ----------------------------------------------------------------
void NFramework::NGraphicsKit::SetShaderConstant(const char *pName, const ivec2 &Value, int Count)
{
	int Location = glGetUniformLocationARB(GetContext().GetShader(), pName);
	//Assert(Location != -1);
	glUniform2ivARB(Location, Count, &Value.x);
}

// ----------------------------------------------------------------
// Name:		SetShaderConstant
// Description: None
// ----------------------------------------------------------------
void NFramework::NGraphicsKit::SetShaderConstant(const char *pName, const ivec3 &Value, int Count)
{
	int Location = glGetUniformLocationARB(GetContext().GetShader(), pName);
	//Assert(Location != -1);
	glUniform3ivARB(Location, Count, &Value.x);
}

// ----------------------------------------------------------------
// Name:		SetShaderConstant
// Description: None
// ----------------------------------------------------------------
void NFramework::NGraphicsKit::SetShaderConstant(const char *pName, const ivec4 &Value, int Count)
{
	int Location = glGetUniformLocationARB(GetContext().GetShader(), pName);
	//Assert(Location != -1);
	glUniform4ivARB(Location, Count, &Value.x);
}

// ----------------------------------------------------------------
// Name:		SetShaderConstant
// Description: None
// ----------------------------------------------------------------
void NFramework::NGraphicsKit::SetShaderConstant(const char *pName, const mat4 &Value, int Count)
{
	int Location = glGetUniformLocationARB(GetContext().GetShader(), pName);
	//Assert(Location != -1);
	glUniformMatrix4fvARB(Location, Count, false, Value.GetPointer());
}

// ----------------------------------------------------------------
// Name:		DrawVertexArray
// Description: None
// ----------------------------------------------------------------
void NFramework::NGraphicsKit::DrawVertexArray(EPrimitive Primitive, const void *pVertexArray, int VertexSize, int Count, int Stride, EType Type)
{
	glVertexPointer(VertexSize, Type, Stride, pVertexArray);
	glDrawArrays(Primitive, 0, Count);

	g_DebuggerData.m_NumDrawCalls++;
}

// ----------------------------------------------------------------
// Name:		DrawIndexedVertexArray
// Description: None
// ----------------------------------------------------------------
void NFramework::NGraphicsKit::DrawIndexedVertexArray(EPrimitive Primitive, const uint16 *pIndexBuffer, uint16 IndexCount, const void *pVertexArray, int VertexSize, int Stride, EType Type)
{
	glVertexPointer(VertexSize, Type, Stride, pVertexArray);
	glDrawElements(Primitive, IndexCount, GL_UNSIGNED_SHORT, pIndexBuffer);

	g_DebuggerData.m_NumDrawCalls++;
}

// ----------------------------------------------------------------
// Name:		GetVertexAttributeHandle
// Description: None
// ----------------------------------------------------------------
int NFramework::NGraphicsKit::GetVertexAttributeHandle(const char *pName)
{
	return glGetAttribLocation(GetContext().GetShader(), pName);
}

// ----------------------------------------------------------------
// Name:		EnableVertexAttribArray
// Description: None
// ----------------------------------------------------------------
void NFramework::NGraphicsKit::EnableVertexAttribArray(int Id)
{
	if (Id == -1)
		return;

	glEnableVertexAttribArray(Id);
}

// ----------------------------------------------------------------
// Name:		DisableVertexAttribArray
// Description: None
// ----------------------------------------------------------------
void NFramework::NGraphicsKit::DisableVertexAttribArray(int Id)
{
	if (Id == -1)
		return;

	glDisableVertexAttribArray(Id);
}

// ----------------------------------------------------------------
// Name:		SetVertexAttribArray
// Description: None
// ----------------------------------------------------------------
void NFramework::NGraphicsKit::SetVertexAttribArray(int Id, const void *pAttribArray, int Size, int Stride, EType Type)
{
	if (Id != -1)
		glVertexAttribPointer(Id, Size, Type, GL_FALSE, Stride, pAttribArray);
}

// ----------------------------------------------------------------
// Name:		SetFramebuffer
// Description: None
// ----------------------------------------------------------------
void NFramework::NGraphicsKit::SetFramebuffer(const CFramebuffer &f)
{
	FW_SCOPE(NGraphicsKit::SetFramebuffer);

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
void NFramework::NGraphicsKit::SetMainFramebuffer()
{
	FW_SCOPE(NGraphicsKit::SetMainFramebuffer);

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

// ----------------------------------------------------------------
// Name:		LoadModelViewMatrix
// Description: None
// ----------------------------------------------------------------
void NFramework::NGraphicsKit::LoadModelViewMatrix(const mat4 &m)
{
	glLoadMatrixf(m.GetPointer());
}

// ----------------------------------------------------------------
// Name:		MultModelViewMatrix
// Description: None
// ----------------------------------------------------------------
void NFramework::NGraphicsKit::MultModelViewMatrix(const mat4 &m)
{
	glMultMatrixf(m.GetPointer());
}

// ----------------------------------------------------------------
// Name:		LoadProjectionMatrix
// Description: None
// ----------------------------------------------------------------
void NFramework::NGraphicsKit::LoadProjectionMatrix(const mat4 &m)
{
	glMatrixMode(GL_PROJECTION);
	glLoadMatrixf(m.GetPointer());
	glMatrixMode(GL_MODELVIEW);
}
