// ----------------------------------------------------------------
// File: opengl.cpp
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#include <foo/ext/3d/3d.h>
#include <framework/base/log.h>
#include <framework/opengl/glew/glew.h>
#include "opengl.h"

using namespace NOpenGL;
using namespace NFramework;

// Local variables
namespace
{
#ifdef FOO_PLATFORM_WIN32
	void (__stdcall *g_pfnSetState[2])(GLenum) = { glDisable, glEnable };
#else
	void (*g_pfnSetState[2])(GLenum) = { glDisable, glEnable };
#endif

	NFoo::N3D::CDevice *g_pFooDevice = 0x0;

	int16 g_Width, g_Height;

	// Inf Perspective Projection
	fp32 g_InfProjectionMaxtrix[4][4] =
	{
		(1.0f / NFoo::tan(PI / 4.0f)) / (4.0f / 3.0f), 0, 0, 0,
		0, 1.0f / NFoo::tan(PI / 4.0f), 0, 0,
		0, 0, -1, -1,
		0, 0, -2, 0
	};

	const fp32 g_BiasMatrix[4][4] = 
	{
		0.5f,	0,		0,		0,
		0,		0.5f,	0,		0,
		0,		0,		0.5f,	0,
		0.5f,	0.5f,	0.5f,	1.0f

		/*

		0.5f,	0,		0,		0.5f,
		0,		0.5f,	0,		0.5f,
		0,		0,		0.5f,	0.5f,
		0,		0,		0,		1.0f
		*/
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
		"Current Tex Coords",		GL_CURRENT_TEXTURE_COORDS,
		"Depth Clear Value",		GL_DEPTH_CLEAR_VALUE,
		"Depth Func",				GL_DEPTH_FUNC,
		"Depth Range",				GL_DEPTH_RANGE,
		"Depth Writemask",			GL_DEPTH_WRITEMASK,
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
		"Maxrix Mode",				GL_MATRIX_MODE,
		"Modelview Stack Depth",	GL_MODELVIEW_STACK_DEPTH,
		"Normalize",				GL_NORMALIZE,
		"Point Size",				GL_POINT_SIZE,
		"Point Smooth",				GL_POINT_SMOOTH,
		"Polygon Mode",				GL_POLYGON_MODE,
		"Polygon Smooth",			GL_POLYGON_SMOOTH,
		"Polygon Stripple",			GL_POLYGON_STIPPLE,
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
		"Stencil Writemask",		GL_STENCIL_WRITEMASK,
		"Texture 1D",				GL_TEXTURE_1D,
		"Texture 2D",				GL_TEXTURE_2D,
		"Texture 3D",				GL_TEXTURE_3D,
		"Texture Cube",				GL_TEXTURE_CUBE_MAP_ARB,
		"Texture Rect",				GL_TEXTURE_RECTANGLE_ARB,
		"Texture Stack Depth",		GL_TEXTURE_STACK_DEPTH,
		0x0,						0
	};}

// ----------------------------------------------------------------
// Name:		Initialize
// Description: None
// ----------------------------------------------------------------
bool NOpenGL::Initialize(int Width, int Height, int ColorBits, int DepthBits, int StencilBits, int Flags)
{
	g_Width = Width;
	g_Height = Height;

	g_pFooDevice = NFoo::N3D::Create3DDevice();

	NFoo::N3D::CMode DisplayMode;
	DisplayMode.Set(NFoo::N3D::CMode::EWidth,		NFoo::N3D::CMode::EType_Specified, Width);
	DisplayMode.Set(NFoo::N3D::CMode::EHeight,		NFoo::N3D::CMode::EType_Specified, Height);
	DisplayMode.Set(NFoo::N3D::CMode::EColorBits,	NFoo::N3D::CMode::EType_Specified, ColorBits);
	DisplayMode.Set(NFoo::N3D::CMode::EDepthBits,	NFoo::N3D::CMode::EType_Specified, DepthBits);
	DisplayMode.Set(NFoo::N3D::CMode::EStencilBits, NFoo::N3D::CMode::EType_Specified, StencilBits);
	DisplayMode.Set(NFoo::N3D::CMode::EFullscreen,	NFoo::N3D::CMode::EType_Specified, Flags & FLAG_FULLSCREEN);

	if (!g_pFooDevice->Init(DisplayMode))
	{
		SafeDelete(g_pFooDevice);
		return false;
	}

	CheckError();

	if (glewInit() != GLEW_OK)
	{
		SafeDelete(g_pFooDevice);
		return false;
	}

	// Init OpenGL States
	glActiveTextureARB(GL_TEXTURE0);
	glClientActiveTextureARB(GL_TEXTURE0);

	glClearColor(0.0f, 0.0f, 0.0f, 1.0f);
	glClearDepth(1);
	glClearStencil(0);

	glColorMask(1,1,1,1);
	glDepthMask(1);
	glStencilMask(~0);

	glHint(GL_PERSPECTIVE_CORRECTION_HINT, GL_NICEST);
	glPolygonMode(GL_FRONT_AND_BACK, GL_FILL);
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

	CheckError();

	return true;
}

// ----------------------------------------------------------------
// Name:		Finalize
// Description: None
// ----------------------------------------------------------------
bool NOpenGL::Finalize()
{
	if (g_pFooDevice)
	{
		g_pFooDevice->Shutdown();
		g_pFooDevice = 0x0;
	}

	return true;
}

// ----------------------------------------------------------------
// Name:		DumpStates
// Description: None
// ----------------------------------------------------------------
void NOpenGL::DumpStates()
{
	fp32 Param[8];
	SOpenGLState *pState = (SOpenGLState *)aOpenGLStates;

	CLog::Write("Dumping OpenGL States:\n");

	while (pState->m_pName)
	{
		glGetFloatv(pState->m_State, Param);
		CLog::Write("  %s: %f\n", pState->m_pName, Param[0]);
		pState++;
	}
}

// ----------------------------------------------------------------
// Name:		SwapBuffers
// Description: None
// ----------------------------------------------------------------
void NOpenGL::SwapBuffers()
{
	g_pFooDevice->SwapBuffers();
}

// ----------------------------------------------------------------
// Name:		Finish
// Description: None
// ----------------------------------------------------------------
void NOpenGL::Finish()
{
	glFinish();
}

// ----------------------------------------------------------------
// Name:		Flush
// Description: None
// ----------------------------------------------------------------
void NOpenGL::Flush()
{
	glFlush();
}

#ifdef FOO_MODE_DEBUG
// ----------------------------------------------------------------
// Name:		CheckErrorInternal
// Description: None
// ----------------------------------------------------------------
bool NOpenGL::CheckErrorInternal(const int8 *pFile, int Line)
{
	int Error;

	while ((Error = glGetError()) != GL_NO_ERROR)
	{
		CLog::Write("%s\n", pFile);
		CLog::Write("\t(%i) : OpenGL error ", Line);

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
bool NOpenGL::CheckExtension(const int8 *pName)
{
	return glewIsExtensionSupported(pName);
}

// ----------------------------------------------------------------
// Name:		GetScreenWidth
// Description: None
// ----------------------------------------------------------------
int NOpenGL::GetScreenWidth()
{
	return g_Width;
}

// ----------------------------------------------------------------
// Name:		GetScreenHeight
// Description: None
// ----------------------------------------------------------------
int NOpenGL::GetScreenHeight()
{
	return g_Height;
}

// ----------------------------------------------------------------
// Name:		GrabScreenContent
// Description: None
// ----------------------------------------------------------------
void NOpenGL::GrabScreenContent(NFoo::CImage &Image)
{
	Image.Create(NFoo::CImage::CFormat(NFoo::CImage::EQuick_RGBi8, g_Width, g_Height));

	glReadPixels(0, 0, g_Width, g_Height, GL_RGB, GL_UNSIGNED_BYTE, Image.Data());
}

// ----------------------------------------------------------------
// Name:		GetModelviewMatrix
// Description: None
// ----------------------------------------------------------------
void NOpenGL::GetModelviewMatrix(fp32 *pMatrix)
{
	glGetFloatv(GL_MODELVIEW_MATRIX, pMatrix);
}

// ----------------------------------------------------------------
// Name:		GetProjectionMatrix
// Description: None
// ----------------------------------------------------------------
void NOpenGL::GetProjectionMatrix(fp32 *pMatrix)
{
	glGetFloatv(GL_PROJECTION_MATRIX, pMatrix);
}

// ----------------------------------------------------------------
// Name:		MultPerspectiveProjection
// Description: None
// ----------------------------------------------------------------
void NOpenGL::MultPerspectiveProjection(fp32 FOV, fp32 NearClip, fp32 FarClip)
{
	MultPerspectiveProjection(FOV, NearClip, FarClip, (fp32)g_Width / (fp32)g_Height);
}

// ----------------------------------------------------------------
// Name:		MultPerspectiveProjection
// Description: None
// ----------------------------------------------------------------
void NOpenGL::MultPerspectiveProjection(fp32 FOV, fp32 NearClip, fp32 FarClip, fp32 AspectRatio)
{
	gluPerspective(FOV, AspectRatio, NearClip, FarClip);
}

// ----------------------------------------------------------------
// Name:		MultInfPerspectiveProjection
// Description: None
// ----------------------------------------------------------------
void NOpenGL::MultInfPerspectiveProjection(fp32 FOV, fp32 NearClip)
{
	MultInfPerspectiveProjection(FOV, NearClip, (fp32)g_Height / (fp32)g_Width);
}

// ----------------------------------------------------------------
// Name:		MultInfPerspectiveProjection
// Description: None
// ----------------------------------------------------------------
void NOpenGL::MultInfPerspectiveProjection(fp32 FOV, fp32 NearClip, fp32 InvAspectRatio)
{
	fp32 f = 1.0f / NFoo::tan(FOV * PI / (180 * 2));

	g_InfProjectionMaxtrix[3][2] = -NearClip;
	g_InfProjectionMaxtrix[0][0] = f * InvAspectRatio;
	g_InfProjectionMaxtrix[1][1] = f;

	glMultMatrixf(&g_InfProjectionMaxtrix[0][0]);
}

// ----------------------------------------------------------------
// Name:		MultOrthoProjection
// Description: None
// ----------------------------------------------------------------
void NOpenGL::MultOrthoProjection(fp32 left, fp32 right, fp32 bottom, fp32 top)
{
	gluOrtho2D(left, right, bottom, top);
}

// ----------------------------------------------------------------
// Name:		MultBiasMatrix
// Description: None
// ----------------------------------------------------------------
void NOpenGL::MultBiasMatrix()
{
	glMultMatrixf((const fp32*)g_BiasMatrix);
}

// ----------------------------------------------------------------
// Name:		QuickLoadPerspectiveProjection
// Description: None
// ----------------------------------------------------------------
void NOpenGL::QuickLoadPerspectiveProjection(fp32 FOV, fp32 NearClip, fp32 FarClip)
{
	glMatrixMode(GL_PROJECTION);
	glLoadIdentity();
	MultPerspectiveProjection(FOV, NearClip, FarClip, (fp32)g_Width / (fp32)g_Height);
	glMatrixMode(GL_MODELVIEW);
}

// ----------------------------------------------------------------
// Name:		QuickLoadPerspectiveProjection
// Description: None
// ----------------------------------------------------------------
void NOpenGL::QuickLoadPerspectiveProjection(fp32 FOV, fp32 NearClip, fp32 FarClip, fp32 AspectRatio)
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
void NOpenGL::QuickLoadInfPerspectiveProjection(fp32 FOV, fp32 NearClip)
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
void NOpenGL::QuickLoadOrthoProjection()
{
	glMatrixMode(GL_PROJECTION);
	glLoadIdentity();
	MultOrthoProjection(0, g_Width, g_Height, 0);
	glMatrixMode(GL_MODELVIEW);
}

// ----------------------------------------------------------------
// Name:		QuickLoadOrthoProjection
// Description: None
// ----------------------------------------------------------------
void NOpenGL::QuickLoadOrthoProjection(fp32 left, fp32 right, fp32 bottom, fp32 top)
{
	glMatrixMode(GL_PROJECTION);
	glLoadIdentity();
	MultOrthoProjection(left, right, bottom, top);
	glMatrixMode(GL_MODELVIEW);
}

// ----------------------------------------------------------------
// Name:		QuickLoadPickMatrix
// Description: None
// ----------------------------------------------------------------
void NOpenGL::QuickLoadPickMatrix(int x, int y, int w, int h)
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
void NOpenGL::QuickDrawTri(int x0, int y0, int x1, int y1, int x2, int y2)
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
void NOpenGL::QuickDrawRect(int x0, int y0, int x1, int y1)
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
void NOpenGL::QuickDrawRect(int x0, int y0, int x1, int y1, int u0, int v0, int u1, int v1)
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
void NOpenGL::QuickDrawRect(int x0, int y0, int x1, int y1, fp32 u0, fp32 v0, fp32 u1, fp32 v1)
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
void NOpenGL::QuickDrawPoint(int x, int y)
{
	glBegin(GL_POINTS);
	glVertex2i(x, y);
	glEnd();
}

// ----------------------------------------------------------------
// Name:		QuickDrawLine
// Description: None
// ----------------------------------------------------------------
void NOpenGL::QuickDrawLine(int x0, int y0, int x1, int y1)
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
void NOpenGL::QuickDrawLine(const vec3 &a, const vec3 &b)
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
void NOpenGL::QuickDrawPoint(const vec3 &p)
{
	glBegin(GL_POINTS);
	glVertex3f(p.x, p.y, p.z);
	glEnd();
}

// ----------------------------------------------------------------
// Name:		QuickDrawTri
// Description: None
// ----------------------------------------------------------------
void NOpenGL::QuickDrawTri(const vec3 &a, const vec3 &b, const vec3 &c)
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
void NOpenGL::QuickDrawQuad(const vec3 &a, const vec3 &b, const vec3 &c, const vec3 &d)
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
void NOpenGL::QuickDrawQuad(const fp32 v[4*3], const fp32 uv[4*2])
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
void NOpenGL::DrawBillboard(const vec3 &Position, fp32 Size)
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

void NOpenGL::ClearBuffers(int Buffers)							{ glClear(Buffers); }

void NOpenGL::EditMatrixMode(int m)								{ glMatrixMode(m); }
void NOpenGL::RestoreMatrixMode()								{ glMatrixMode(GL_MODELVIEW); }
void NOpenGL::LoadMatrix(const fp32 *pMatrix)					{ glLoadMatrixf(pMatrix); }
void NOpenGL::MultMatrix(const fp32 *pMatrix)					{ glMultMatrixf(pMatrix); }
void NOpenGL::LoadIdentityMatrix()								{ glLoadIdentity(); }
void NOpenGL::Translate(const vec3 &v)							{ glTranslatef(v.x, v.y, v.z); }
void NOpenGL::Translate(fp32 x, fp32 y, fp32 z)					{ glTranslatef(x, y, z); }
void NOpenGL::Rotate(fp32 Angle, const vec3 &Axis)				{ glRotatef(Angle, Axis.x, Axis.y, Axis.z); }
void NOpenGL::Rotate(fp32 Angle, fp32 x, fp32 y, fp32 z)		{ glRotatef(Angle, x, y, z); }
void NOpenGL::Scale(const vec3 &v)								{ glScalef(v.x, v.y, v.z); }
void NOpenGL::Scale(fp32 x, fp32 y, fp32 z)						{ glScalef(x, y, z); }
void NOpenGL::LookAt(const vec3 &o, const vec3 &p, const vec3 &u) { gluLookAt(o.x, o.y, o.z, p.x, p.y, p.z, u.x, u.y, u.z); }

void NOpenGL::PushTransform()									{ glPushMatrix(); }
void NOpenGL::PushProjection()									{ glMatrixMode(GL_PROJECTION); glPushMatrix(); glMatrixMode(GL_MODELVIEW); }
void NOpenGL::PopTransform()									{ glPopMatrix(); }
void NOpenGL::PopProjection()									{ glMatrixMode(GL_PROJECTION); glPopMatrix(); glMatrixMode(GL_MODELVIEW); }

void NOpenGL::SetViewport(int x, int y, int w, int h)			{ glViewport(x, y, w, h); }
void NOpenGL::RestoreViewport()									{ glViewport(0, 0, g_Width, g_Height); }

void NOpenGL::SetColor(const vec3 &v)							{ glColor3f(v.x, v.y, v.z); }
void NOpenGL::SetColor(const ivec3 &v)							{ glColor3ub(v.x, v.y, v.z); }
void NOpenGL::SetColor(const ubvec3 &v)							{ glColor3ub(v.x, v.y, v.z); }
void NOpenGL::SetColor(fp32 a, fp32 b, fp32 c)					{ glColor3f(a, b, c); }
void NOpenGL::SetColor(fp32 a, fp32 b, fp32 c, fp32 d)			{ glColor4f(a, b, c, d); }
void NOpenGL::SetColor(int a, int b, int c)						{ glColor3ub(a, b, c); }
void NOpenGL::SetColor(int a, int b, int c, int d)				{ glColor4ub(a, b, c, d); }

void NOpenGL::SetColorMask(bool r, bool g, bool b, bool a)		{ glColorMask(r, g, b, a); }
void NOpenGL::SetClearColor(fp32 a, fp32 b, fp32 c, fp32 d)		{ glClearColor(a, b, c, d); }

void NOpenGL::SetAlphaTest(bool b)								{ g_pfnSetState[b](GL_ALPHA_TEST); }
void NOpenGL::SetAlphaFunc(int Func, fp32 Ref)					{ glAlphaFunc(Func, Ref); }
void NOpenGL::SetCullFace(bool b)								{ g_pfnSetState[b](GL_CULL_FACE); }
void NOpenGL::SetCullBackFace(bool b)							{ if (b) glCullFace(GL_BACK); else glCullFace(GL_FRONT); }
void NOpenGL::SetDepthTest(bool b)								{ g_pfnSetState[b](GL_DEPTH_TEST); }
void NOpenGL::SetDepthMask(bool b)								{ glDepthMask(b); }
void NOpenGL::SetDepthFunc(int Func)							{ glDepthFunc(Func); }

void NOpenGL::SetStencilTest(bool b)							{ g_pfnSetState[b](GL_STENCIL_TEST); }
void NOpenGL::SetStencilOp(int Fail, int ZFail, int ZPass)		{ glStencilOp(Fail, ZFail, ZPass); }
void NOpenGL::SetStencilOpBack(int Fail, int ZFail, int ZPass)	{ glStencilOpSeparate(GL_BACK, Fail, ZFail, ZPass); }
void NOpenGL::SetStencilOpFront(int Fail, int ZFail, int ZPass) { glStencilOpSeparate(GL_FRONT, Fail, ZFail, ZPass); }
void NOpenGL::SetStencilFunc(int Func, int Ref, int Mask)		{ glStencilFunc(Func, Ref, Mask); }
void NOpenGL::SetStencilFunc(int FrontFunc, int BackFunc, int Ref, int Mask) { glStencilFuncSeparate(FrontFunc, BackFunc, Ref, Mask); }

void NOpenGL::SetTextureUnit(int i)								{ glActiveTextureARB(GL_TEXTURE0 + i); }
void NOpenGL::SetTexture1D(bool b)								{ g_pfnSetState[b](GL_TEXTURE_1D); }
void NOpenGL::SetTexture2D(bool b)								{ g_pfnSetState[b](GL_TEXTURE_2D); }
void NOpenGL::SetTexture3D(bool b)								{ g_pfnSetState[b](GL_TEXTURE_3D); }
void NOpenGL::SetTextureCube(bool b)							{ g_pfnSetState[b](GL_TEXTURE_CUBE_MAP_ARB); }
void NOpenGL::SetTextureRect(bool b)							{ g_pfnSetState[b](GL_TEXTURE_RECTANGLE_ARB); }

void NOpenGL::PushStates()										{ glPushAttrib(GL_ALL_ATTRIB_BITS); }
void NOpenGL::PopStates()										{ glPopAttrib(); }

void NOpenGL::EnableBlend(int s, int d)							{ glEnable(GL_BLEND); glBlendFunc(s, d); }
void NOpenGL::DisableBlend()									{ glDisable(GL_BLEND); }

void NOpenGL::SetPointSize(fp32 Size)							{ glPointSize(Size); }
void NOpenGL::SetLineWidth(fp32 Size)							{ glLineWidth(Size); }
void NOpenGL::SetPolygonMode(int Mode)							{ glPolygonMode(GL_FRONT_AND_BACK, Mode); }

void NOpenGL::EnableScissorTest(int x0, int y0, int x1, int y1)	{ glEnable(GL_SCISSOR_TEST); glScissor(x0, g_Height-y1, x1-x0, y1-y0); }
void NOpenGL::DisableScissorTest()								{ glDisable(GL_SCISSOR_TEST); }

void NOpenGL::EnableLineStipple(int Factor, uint16 Pattern)		{ glEnable(GL_LINE_STIPPLE); glLineStipple(Factor, Pattern); }
void NOpenGL::DisableLineStipple()								{ glDisable(GL_LINE_STIPPLE); }

void NOpenGL::BeginSelection(uintr BufferSize, uintr *pBuffer)	{ glSelectBuffer(BufferSize, pBuffer); glRenderMode(GL_SELECT); glPushName(0); }
int  NOpenGL::EndSelection()									{ glPopName(); return glRenderMode(GL_RENDER); }
void NOpenGL::LoadName(int n)									{ glLoadName(n); }

#include "texture.cpp"
#include "animatedtexture.cpp"
#include "framebuffer.cpp"
#include "occlusionquery.cpp"
#include "vertexbuffer.cpp"
#include "shader.cpp"
