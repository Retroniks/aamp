// ----------------------------------------------------------------
// File: graphics.cpp
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#include <glew/glew.h>
#include <glfw/include/GL/glfw.h>

#include <framework/base/log.h>
#include <framework/base/libc.h>
#include "framebuffer.h"
#include "graphics.h"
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

	fp32 g_InfProjectionMaxtrix[4][4] =
	{
		(1.0f / Tan(Pi / 4.0f)) / (4.0f / 3.0f), 0, 0, 0,
		0, 1.0f / Tan(Pi / 4.0f), 0, 0,
		0, 0, -1, -1,
		0, 0, -2, 0
	};

	const uint g_DrawBuffersConstants[] =
	{
		GL_COLOR_ATTACHMENT0_EXT, GL_COLOR_ATTACHMENT1_EXT,
		GL_COLOR_ATTACHMENT2_EXT, GL_COLOR_ATTACHMENT3_EXT,
		GL_COLOR_ATTACHMENT4_EXT, GL_COLOR_ATTACHMENT5_EXT,
		GL_COLOR_ATTACHMENT6_EXT, GL_COLOR_ATTACHMENT7_EXT
	};

	// Useful OpenGL States
	const struct SOpenGLState
	{
		const char *m_pName;
		uint32 m_State;
	} aOpenGLStates[] = {
		"Alpha Test",				GL_ALPHA_TEST,
		"Alpha Test Func",			GL_ALPHA_TEST_FUNC,
		"Alpha Test Ref",			GL_ALPHA_TEST_REF,
		"Blend",					GL_BLEND,
		"Blend Dst",				GL_BLEND_DST,
		"Blend Src",				GL_BLEND_SRC,
		"Cull Face",				GL_CULL_FACE,
		"Cull Face Mode",			GL_CULL_FACE_MODE,
		"Current Color",			GL_CURRENT_COLOR,
		"Current Normal",			GL_CURRENT_NORMAL,
		"Current Texcoords",		GL_CURRENT_TEXTURE_COORDS,
		"Depth Clear Value",		GL_DEPTH_CLEAR_VALUE,
		"Depth Func",				GL_DEPTH_FUNC,
		"Depth Range",				GL_DEPTH_RANGE,
		"Depth Write Mask",			GL_DEPTH_WRITEMASK,
		"Draw Buffer",				GL_DRAW_BUFFER,
		"Edge Flag",				GL_EDGE_FLAG,
		"Fog",						GL_FOG,
		"Lighting",					GL_LIGHTING,
		"Line Smooth",				GL_LINE_SMOOTH,
		"Line Stipple",				GL_LINE_STIPPLE,
		"Line Width",				GL_LINE_WIDTH,
		"List Base",				GL_LIST_BASE,
		"List Index",				GL_LIST_INDEX,
		"List Mode",				GL_LIST_MODE,
		"Matrix Mode",				GL_MATRIX_MODE,
		"Modelview Stack Depth",	GL_MODELVIEW_STACK_DEPTH,
		"Normalize",				GL_NORMALIZE,
		"Point Size",				GL_POINT_SIZE,
		"Point Smooth",				GL_POINT_SMOOTH,
		"Polygon Mode",				GL_POLYGON_MODE,
		"Polygon Smooth",			GL_POLYGON_SMOOTH,
		"Polygon Stipple",			GL_POLYGON_STIPPLE,
		"Projection Stack Depth",	GL_PROJECTION_STACK_DEPTH,
		"Read Buffer",				GL_READ_BUFFER,
		"Render Mode",				GL_RENDER_MODE,
		"Scissor Test",				GL_SCISSOR_TEST,
		"Stencil Clear Value",		GL_STENCIL_CLEAR_VALUE,
		"Stencil Fail",				GL_STENCIL_FAIL,
		"Stencil Func",				GL_STENCIL_FUNC,
		"Stencil Pass Depth Fail",	GL_STENCIL_PASS_DEPTH_FAIL,
		"Stencil Pass Depth Pass",	GL_STENCIL_PASS_DEPTH_PASS,
		"Stencil Ref",				GL_STENCIL_REF,
		"Stencil Test",				GL_STENCIL_TEST,
		"Stencil Value Mask",		GL_STENCIL_VALUE_MASK,
		"Stencil Write Mask",		GL_STENCIL_WRITEMASK,
		"Texture 1D",				GL_TEXTURE_1D,
		"Texture 2D",				GL_TEXTURE_2D,
		"Texture 3D",				GL_TEXTURE_3D,
		"Texture Cube",				GL_TEXTURE_CUBE_MAP_ARB,
		"Texture Rectangle",		GL_TEXTURE_RECTANGLE_ARB,
		"Texture Stack Depth",		GL_TEXTURE_STACK_DEPTH,
		0x0,						0
	};

	CContext g_Context;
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
	m_Width = Width;
	m_Height = Height;
	m_ColorBufferBits = ColorBits;
	m_DepthBufferBits = DepthBits;
	m_StencilBufferBits = StencilBits;
	m_Fullscreen = (Flags & FLAG_FULLSCREEN) > 0;
	m_Shader = 0;

	if (!glfwOpenWindow(Width, Height, 8, 8, 8, 8, DepthBits, StencilBits, m_Fullscreen ? GLFW_FULLSCREEN : GLFW_WINDOW))
		return false;

	glfwSetWindowTitle(pName);

	if (glewInit() != GLEW_OK)
		return false;

	CheckError();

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
	glActiveTextureARB(GL_TEXTURE0);
	glClientActiveTextureARB(GL_TEXTURE0);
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
	glfwCloseWindow();

	return true;
}

// ----------------------------------------------------------------
// Name:		DumpStates
// Description: None
// ----------------------------------------------------------------
void NGraphics::CContext::DumpStates()
{
	fp32 Param[8];
	SOpenGLState *pState = (SOpenGLState *)aOpenGLStates;

	CLog::Write("OpenGL States:\n");

	while (pState->m_pName)
	{
		glGetFloatv(pState->m_State, Param);
		CLog::Write("  %s: %f\n", pState->m_pName, Param[0]);
		pState++;
	}
}
#include <framework/base/timer.h>
// ----------------------------------------------------------------
// Name:		SwapBuffers
// Description: None
// ----------------------------------------------------------------
void NGraphics::CContext::SwapBuffers()
{
	static CTimer Timer;
	static char buf[16];

	glfwSwapBuffers();

	float Fps = 1.0f / Timer.GetElapsedTime();
	Timer.Reset();

	StringFormat(buf, 16, "%f", Fps);

	glfwSetWindowTitle(buf);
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
// Name:		CheckExtension
// Description: None
// ----------------------------------------------------------------
bool NGraphics::CheckExtension(const char *pName)
{
	return glewIsExtensionSupported(pName) != 0;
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

	g_InfProjectionMaxtrix[3][2] = -NearClip;
	g_InfProjectionMaxtrix[0][0] = f * InvAspectRatio;
	g_InfProjectionMaxtrix[1][1] = f;

	glMultMatrixf(&g_InfProjectionMaxtrix[0][0]);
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
void NGraphics::QuickLoadOrthoProjection()
{
	glMatrixMode(GL_PROJECTION);
	glLoadIdentity();
	MultOrthoProjection(0, GetContext().GetWidth(), GetContext().GetHeight(), 0);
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

// ----------------------------------------------------------------
// Name:		QuickDrawTri
// Description: None
// ----------------------------------------------------------------
void NGraphics::QuickDrawTri(int x0, int y0, int x1, int y1, int x2, int y2)
{
	glBegin(GL_TRIANGLES);
	glVertex2i(x0, y0);
	glVertex2i(x1, y1);
	glVertex2i(x2, y2);
	glEnd();
}

// ----------------------------------------------------------------
// Name:		QuickDrawRect
// Description: None
// ----------------------------------------------------------------
void NGraphics::QuickDrawRect(int x0, int y0, int x1, int y1)
{
	glBegin(GL_QUADS);
	glVertex2i(x0, y0);
	glVertex2i(x0, y1);
	glVertex2i(x1, y1);
	glVertex2i(x1, y0);
	glEnd();
}

// ----------------------------------------------------------------
// Name:		QuickDrawRect
// Description: None
// ----------------------------------------------------------------
void NGraphics::QuickDrawRect(int x0, int y0, int x1, int y1, int u0, int v0, int u1, int v1)
{
	glBegin(GL_QUADS);
	glTexCoord2i(u0, v0);
	glVertex2i(x0, y0);
	glTexCoord2i(u0, v1);
	glVertex2i(x0, y1);
	glTexCoord2i(u1, v1);
	glVertex2i(x1, y1);
	glTexCoord2i(u1, v0);
	glVertex2i(x1, y0);
	glEnd();
}

// ----------------------------------------------------------------
// Name:		QuickDrawRect
// Description: None
// ----------------------------------------------------------------
void NGraphics::QuickDrawRect(int x0, int y0, int x1, int y1, fp32 u0, fp32 v0, fp32 u1, fp32 v1)
{
	glBegin(GL_QUADS);
	glTexCoord2f(u0, v0);
	glVertex2i(x0, y0);
	glTexCoord2f(u0, v1);
	glVertex2i(x0, y1);
	glTexCoord2f(u1, v1);
	glVertex2i(x1, y1);
	glTexCoord2f(u1, v0);
	glVertex2i(x1, y0);
	glEnd();
}

// ----------------------------------------------------------------
// Name:		QuickDrawPoint
// Description: None
// ----------------------------------------------------------------
void NGraphics::QuickDrawPoint(int x, int y)
{
	glBegin(GL_POINTS);
	glVertex2i(x, y);
	glEnd();
}

// ----------------------------------------------------------------
// Name:		QuickDrawLine
// Description: None
// ----------------------------------------------------------------
void NGraphics::QuickDrawLine(int x0, int y0, int x1, int y1)
{
	glBegin(GL_LINES);
	glVertex2i(x0, y0);
	glVertex2i(x1, y1);
	glEnd();
}

// ----------------------------------------------------------------
// Name:		QuickDrawLine
// Description: None
// ----------------------------------------------------------------
void NGraphics::QuickDrawLine(const vec3 &a, const vec3 &b)
{
	glBegin(GL_LINES);
	glVertex3f(a.x, a.y, a.z);
	glVertex3f(b.x, b.y, b.z);
	glEnd();
}

// ----------------------------------------------------------------
// Name:		QuickDrawPoint
// Description: None
// ----------------------------------------------------------------
void NGraphics::QuickDrawPoint(const vec3 &p)
{
	glBegin(GL_POINTS);
	glVertex3f(p.x, p.y, p.z);
	glEnd();
}

// ----------------------------------------------------------------
// Name:		QuickDrawTri
// Description: None
// ----------------------------------------------------------------
void NGraphics::QuickDrawTri(const vec3 &a, const vec3 &b, const vec3 &c)
{
	glBegin(GL_TRIANGLES);
	glVertex3f(a.x, a.y, a.z);
	glVertex3f(b.x, b.y, b.z);
	glVertex3f(c.x, c.y, c.z);
	glEnd();
}

// ----------------------------------------------------------------
// Name:		QuickDrawQuad
// Description: None
// ----------------------------------------------------------------
void NGraphics::QuickDrawQuad(const vec3 &a, const vec3 &b, const vec3 &c, const vec3 &d)
{
	glBegin(GL_QUADS);
	glVertex3f(a.x, a.y, a.z);
	glVertex3f(b.x, b.y, b.z);
	glVertex3f(c.x, c.y, c.z);
	glVertex3f(d.x, d.y, d.z);
	glEnd();
}

// ----------------------------------------------------------------
// Name:		QuickDrawQuad
// Description: None
// ----------------------------------------------------------------
void NGraphics::QuickDrawQuad(const fp32 v[4*3], const fp32 uv[4*2])
{
	glBegin(GL_QUADS);
	glTexCoord2f(uv[0], uv[1]);
	glVertex3f(v[0], v[1], v[2]);

	glTexCoord2f(uv[2], uv[3]);
	glVertex3f(v[3], v[4], v[5]);

	glTexCoord2f(uv[4], uv[5]);
	glVertex3f(v[6], v[7], v[8]);

	glTexCoord2f(uv[6], uv[7]);
	glVertex3f(v[9], v[10], v[11]);
	glEnd();
}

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

void NGraphics::Clear(int Buffers)									{ glClear(Buffers); }

void NGraphics::EditMatrixMode(int m)								{ glMatrixMode(m); }
void NGraphics::RestoreMatrixMode()									{ glMatrixMode(GL_MODELVIEW); }
void NGraphics::LoadMatrix(const fp32 *pMatrix)						{ glLoadMatrixf(pMatrix); }
void NGraphics::MultMatrix(const fp32 *pMatrix)						{ glMultMatrixf(pMatrix); }
void NGraphics::LoadIdentityMatrix()								{ glLoadIdentity(); }
void NGraphics::Translate(const ivec2 &v)							{ glTranslatef((fp32)v.x, (fp32)v.y, 0.0f); }
void NGraphics::Translate(const vec3 &v)							{ glTranslatef(v.x, v.y, v.z); }
void NGraphics::Translate(fp32 x, fp32 y, fp32 z)					{ glTranslatef(x, y, z); }
void NGraphics::Rotate(fp32 Angle, const vec3 &Axis)				{ glRotatef(Angle, Axis.x, Axis.y, Axis.z); }
void NGraphics::Rotate(fp32 Angle, fp32 x, fp32 y, fp32 z)			{ glRotatef(Angle, x, y, z); }
void NGraphics::Scale(const vec3 &v)								{ glScalef(v.x, v.y, v.z); }
void NGraphics::Scale(fp32 x, fp32 y, fp32 z)						{ glScalef(x, y, z); }
void NGraphics::LookAt(const vec3 &o, const vec3 &p, const vec3 &u) { gluLookAt(o.x, o.y, o.z, p.x, p.y, p.z, u.x, u.y, u.z); }

void NGraphics::PushTransform()										{ glPushMatrix(); }
void NGraphics::PushProjection()									{ glMatrixMode(GL_PROJECTION); glPushMatrix(); glMatrixMode(GL_MODELVIEW); }
void NGraphics::PopTransform()										{ glPopMatrix(); }
void NGraphics::PopProjection()										{ glMatrixMode(GL_PROJECTION); glPopMatrix(); glMatrixMode(GL_MODELVIEW); }

void NGraphics::SetViewport(int x, int y, int w, int h)				{ glViewport(x, y, w, h); }
void NGraphics::RestoreViewport()									{ glViewport(0, 0, GetContext().GetWidth(), GetContext().GetHeight()); }

void NGraphics::SetColor(const vec3 &v)								{ glColor3f(v.x, v.y, v.z); }
void NGraphics::SetColor(const ivec3 &v)							{ glColor3ub(v.x, v.y, v.z); }
void NGraphics::SetColor(const ubvec3 &v)							{ glColor3ub(v.x, v.y, v.z); }
void NGraphics::SetColor(fp32 a, fp32 b, fp32 c)					{ glColor3f(a, b, c); }
void NGraphics::SetColor(fp32 a, fp32 b, fp32 c, fp32 d)			{ glColor4f(a, b, c, d); }
void NGraphics::SetColor(int a, int b, int c)						{ glColor3ub(a, b, c); }
void NGraphics::SetColor(int a, int b, int c, int d)				{ glColor4ub(a, b, c, d); }

void NGraphics::SetColorWrite(bool r, bool g, bool b, bool a)		{ glColorMask(r, g, b, a); }
void NGraphics::SetClearColor(fp32 a, fp32 b, fp32 c, fp32 d)		{ glClearColor(a, b, c, d); }

void NGraphics::SetAlphaTest(bool b)								{ g_pfnSetState[b](GL_ALPHA_TEST); }
void NGraphics::SetAlphaFunc(int Func, fp32 Ref)					{ glAlphaFunc(Func, Ref); }
void NGraphics::SetDepthTest(bool b)								{ g_pfnSetState[b](GL_DEPTH_TEST); }
void NGraphics::SetDepthWrite(bool b)								{ glDepthMask(b); }
void NGraphics::SetDepthFunc(int Func)								{ glDepthFunc(Func); }

void NGraphics::SetClearStencil(int s)								{ glClearStencil(s); }
void NGraphics::SetStencilTest(bool b)								{ g_pfnSetState[b](GL_STENCIL_TEST); }
void NGraphics::SetStencilMask(int m)								{ glStencilMask(m); }
void NGraphics::SetStencilOp(int Fail, int ZFail, int ZPass)		{ glStencilOp(Fail, ZFail, ZPass); }
void NGraphics::SetStencilOpBack(int Fail, int ZFail, int ZPass)	{ glStencilOpSeparate(GL_BACK, Fail, ZFail, ZPass); }
void NGraphics::SetStencilOpFront(int Fail, int ZFail, int ZPass)	{ glStencilOpSeparate(GL_FRONT, Fail, ZFail, ZPass); }
void NGraphics::SetStencilFunc(int Func, int Ref, int Mask)			{ glStencilFunc(Func, Ref, Mask); }
void NGraphics::SetStencilFunc(int FrontFunc, int BackFunc, int Ref, int Mask) { glStencilFuncSeparate(FrontFunc, BackFunc, Ref, Mask); }

void NGraphics::SetTextureUnit(int i)								{ glActiveTextureARB(GL_TEXTURE0 + i); }
void NGraphics::SetTexture1D(bool b)								{ g_pfnSetState[b](GL_TEXTURE_1D); }
void NGraphics::SetTexture2D(bool b)								{ g_pfnSetState[b](GL_TEXTURE_2D); }
void NGraphics::SetTexture3D(bool b)								{ g_pfnSetState[b](GL_TEXTURE_3D); }
void NGraphics::SetTextureCube(bool b)								{ g_pfnSetState[b](GL_TEXTURE_CUBE_MAP_ARB); }
void NGraphics::SetTextureRect(bool b)								{ g_pfnSetState[b](GL_TEXTURE_RECTANGLE_ARB); }

void NGraphics::PushStates()										{ glPushAttrib(GL_ALL_ATTRIB_BITS); }
void NGraphics::PopStates()											{ glPopAttrib(); }

void NGraphics::EnableBlend(int s, int d)							{ glEnable(GL_BLEND); glBlendFunc(s, d); }
void NGraphics::DisableBlend()										{ glDisable(GL_BLEND); }

void NGraphics::SetPointSize(fp32 Size)								{ glPointSize(Size); }
void NGraphics::SetLineWidth(fp32 Size)								{ glLineWidth(Size); }
void NGraphics::SetPolygonMode(int Mode)							{ glPolygonMode(GL_FRONT_AND_BACK, Mode); }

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
void NFramework::NGraphics::SetShader(int Handle)
{
	GetContext().SetShader(Handle);
	glUseProgramObjectARB(Handle);
}

// ----------------------------------------------------------------
// Name:		SetShaderConstant
// Description: None
// ----------------------------------------------------------------
void NFramework::NGraphics::SetShaderConstant(const char *pName, int Value)
{
	int Location = glGetUniformLocationARB(GetContext().GetShader(), pName);
	glUniform1iARB(Location, Value);
}

// ----------------------------------------------------------------
// Name:		SetShaderConstant
// Description: None
// ----------------------------------------------------------------
void NFramework::NGraphics::SetShaderConstant(const char *pName, fp32 Value)
{
	int Location = glGetUniformLocationARB(GetContext().GetShader(), pName);
	glUniform1fARB(Location, Value);
}

// ----------------------------------------------------------------
// Name:		SetShaderConstant
// Description: None
// ----------------------------------------------------------------
void NFramework::NGraphics::SetShaderConstant(const char *pName, const vec2 &Value)
{
	int Location = glGetUniformLocationARB(GetContext().GetShader(), pName);
	glUniform2fvARB(Location, 1, &Value.x);
}

// ----------------------------------------------------------------
// Name:		SetShaderConstant
// Description: None
// ----------------------------------------------------------------
void NFramework::NGraphics::SetShaderConstant(const char *pName, const vec3 &Value)
{
	int Location = glGetUniformLocationARB(GetContext().GetShader(), pName);
	glUniform3fvARB(Location, 1, &Value.x);
}

// ----------------------------------------------------------------
// Name:		SetShaderConstant
// Description: None
// ----------------------------------------------------------------
void NFramework::NGraphics::SetShaderConstant(const char *pName, const mat4 &Value)
{
	int Location = glGetUniformLocationARB(GetContext().GetShader(), pName);
	glUniformMatrix4fvARB(Location, 1, false, Value.GetPointer());
}

// ----------------------------------------------------------------
// Name:		DrawVertexArray
// Description: None
// ----------------------------------------------------------------
void NFramework::NGraphics::DrawVertexArray(EPrimitive Primitive, int VertexComponents, int VertexCount, const void *pVertexArray, int Stride)
{
	glVertexPointer(VertexComponents, GL_FLOAT, Stride, pVertexArray);
	glDrawArrays(Primitive, 0, VertexCount);
}

// ----------------------------------------------------------------
// Name:		DrawIndexedVertexArray
// Description: None
// ----------------------------------------------------------------
void NFramework::NGraphics::DrawIndexedVertexArray(EPrimitive Primitive, uint16 IndexCount, const uint16 *pIndexBuffer, int VertexComponents, const void *pVertexArray, int Stride)
{
	glVertexPointer(VertexComponents, GL_FLOAT, Stride, pVertexArray);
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
void NFramework::NGraphics::SetVertexAttribArray(int Id, const float *pAttribArray, int Size, int Stride /*= 0*/)
{
	if (Id == -1)
		return;

	glVertexAttribPointer(Id, Size, GL_FLOAT, GL_FALSE, Stride, pAttribArray);
}

// ----------------------------------------------------------------
// Name:		SetFramebuffer
// Description: None
// ----------------------------------------------------------------
void NFramework::NGraphics::SetFramebuffer(const CFramebuffer &f)
{
	glViewport(0, 0, f.GetWidth(), f.GetHeight());
	glBindFramebufferEXT(GL_FRAMEBUFFER_EXT, f.GetHandle());

	if (f.HasColorTexture())
	{
		glDrawBuffers(f.GetNumColorTextures(), g_DrawBuffersConstants);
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
void NFramework::NGraphics::SetCullFace(ECull Cull)
{
	switch (Cull)
	{
		case CULL_NONE:
			glDisable(GL_CULL_FACE);
			break;
		case CULL_BACK:
			glEnable(GL_CULL_FACE);
			glCullFace(GL_BACK);
			break;
		case CULL_FRONT:
			glEnable(GL_CULL_FACE);
			glCullFace(GL_FRONT);
			break;
	}
}

// ----------------------------------------------------------------
// Name:		LoadMatrix
// Description: None
// ----------------------------------------------------------------
void NFramework::NGraphics::LoadMatrix(const mat4 &m)
{
	glLoadMatrixf(m.GetPointer());
}

// ----------------------------------------------------------------
// Name:		MultMatrix
// Description: None
// ----------------------------------------------------------------
void NFramework::NGraphics::MultMatrix(const mat4 &m)
{
	glMultMatrixf(m.GetPointer());
}
