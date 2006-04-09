// ----------------------------------------------------------------
// File: opengl.cpp
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#include <foo/ext/3d/3d.h>
#include <framework/opengl/glew/glew.h>
#include "opengl.h"

using namespace NOpenGL;

// Local variables
namespace
{
#ifdef FOO_PLATFORM_WIN32
	void (__stdcall *g_pfnSetState[2])(GLenum) = { glDisable, glEnable };
#else
	void (*g_pfnSetState[2])(GLenum) = { glDisable, glEnable };
#endif

	NFoo::N3D::CDevice *g_pFooDevice;

	int16 g_Width, g_Height;

	fp32 g_InfProjectionMaxtrix[4][4] =	{
		(1.0f / NFoo::tan(PI / 4.0f)) / (4.0f / 3.0f), 0, 0, 0,
		0, 1.0f / NFoo::tan(PI / 4.0f), 0, 0,
		0, 0, -1, -1,
		0, 0, -2, 0
	};
}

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
	DisplayMode.Set(NFoo::N3D::CMode::EFullscreen,	NFoo::N3D::CMode::EType_Specified, Flags & EFlag_Fullscreen);

	if (!g_pFooDevice->Init(DisplayMode))
		return false;

	glewInit();

	// Init OpenGL States
	glActiveTextureARB(0);
	glClientActiveTextureARB(0);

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

	return true;
}

// ----------------------------------------------------------------
// Name:		Finalize
// Description: None
// ----------------------------------------------------------------
bool NOpenGL::Finalize()
{
	SafeDelete(g_pFooDevice);

	return true;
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
// Name:		LoadPerspectiveProjection
// Description: None
// ----------------------------------------------------------------
void NOpenGL::LoadPerspectiveProjection(fp32 FOV, fp32 NearClip, fp32 FarClip)
{
	LoadPerspectiveProjection(FOV, NearClip, FarClip, (fp32)g_Width / (fp32)g_Height);
}

// ----------------------------------------------------------------
// Name:		LoadPerspectiveProjection
// Description: None
// ----------------------------------------------------------------
void NOpenGL::LoadPerspectiveProjection(fp32 FOV, fp32 NearClip, fp32 FarClip, fp32 AspectRatio)
{
	glMatrixMode(GL_PROJECTION);
	glLoadIdentity();
	gluPerspective(FOV, AspectRatio, NearClip, FarClip);
	glMatrixMode(GL_MODELVIEW);
}

// ----------------------------------------------------------------
// Name:		LoadInfPerspectiveProjection
// Description: None
// ----------------------------------------------------------------
void NOpenGL::LoadInfPerspectiveProjection(fp32 FOV, fp32 NearClip)
{
	LoadInfPerspectiveProjection(FOV, NearClip, (fp32)g_Height / (fp32)g_Width);
}

// ----------------------------------------------------------------
// Name:		LoadInfPerspectiveProjection
// Description: None
// ----------------------------------------------------------------
void NOpenGL::LoadInfPerspectiveProjection(fp32 FOV, fp32 NearClip, fp32 InvAspectRatio)
{
	fp32 f = 1.0f / NFoo::tan(FOV * PI / (180 * 2));

	g_InfProjectionMaxtrix[3][2] = -NearClip;
	g_InfProjectionMaxtrix[0][0] = f * InvAspectRatio;
	g_InfProjectionMaxtrix[1][1] = f;

	glMatrixMode(GL_PROJECTION);
	glLoadMatrixf(&g_InfProjectionMaxtrix[0][0]);
	glMatrixMode(GL_MODELVIEW);
}

// ----------------------------------------------------------------
// Name:		LoadOrthoProjection
// Description: None
// ----------------------------------------------------------------
void NOpenGL::LoadOrthoProjection()
{
	LoadOrthoProjection(0, g_Width, g_Height, 0);
}

// ----------------------------------------------------------------
// Name:		LoadOrthoProjection
// Description: None
// ----------------------------------------------------------------
void NOpenGL::LoadOrthoProjection(fp32 left, fp32 right, fp32 bottom, fp32 top)
{
	glMatrixMode(GL_PROJECTION);
	glLoadIdentity();
	gluOrtho2D(left, right, bottom, top);
	glMatrixMode(GL_MODELVIEW);
}

// ----------------------------------------------------------------
// Name:		LoadPickMatrix
// Description: None
// ----------------------------------------------------------------
void NOpenGL::LoadPickMatrix(int x, int y, int w, int h)
{
	fp32 ProjMatrix[16];
	int Viewport[4];

	glGetFloatv(GL_PROJECTION_MATRIX, ProjMatrix);
	glGetIntegerv(GL_VIEWPORT, Viewport);

	glMatrixMode(GL_PROJECTION);	
	glPushMatrix();
	glLoadIdentity();
	gluPickMatrix(x, Viewport[3] - y, w, h, Viewport);
	glMultMatrixf(ProjMatrix);
	glMatrixMode(GL_MODELVIEW);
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
// Name:		QuickDrawQuad
// Description: None
// ----------------------------------------------------------------
void NOpenGL::QuickDrawQuad(const ivec2 aVertices[4], const vec2 aUV[4])
{
	glBegin(GL_QUADS);
	glTexCoord2f(aUV[0].x, aUV[0].y);
	glVertex2i(aVertices[0].x, aVertices[0].y);

	glTexCoord2f(aUV[1].x, aUV[1].y);
	glVertex2i(aVertices[1].x, aVertices[1].y);

	glTexCoord2f(aUV[2].x, aUV[2].y);
	glVertex2i(aVertices[2].x, aVertices[2].y);

	glTexCoord2f(aUV[3].x, aUV[3].y);
	glVertex2i(aVertices[3].x, aVertices[3].y);
	glEnd();
}

void NOpenGL::ClearBuffers(int Buffers)							{ glClear(Buffers); }

void NOpenGL::LoadMatrix(fp32 *pMatrix)							{ glLoadMatrixf(pMatrix); }
void NOpenGL::MultMatrix(fp32 *pMatrix)							{ glMultMatrixf(pMatrix); }
void NOpenGL::Translate(const vec3 &v)							{ glTranslatef(v.x, v.y, v.z); }
void NOpenGL::Translate(fp32 x, fp32 y, fp32 z)					{ glTranslatef(x, y, z); }
void NOpenGL::Rotate(fp32 Angle, const vec3 &Axis)				{ glRotatef(Angle, Axis.x, Axis.y, Axis.z); }
void NOpenGL::Rotate(fp32 Angle, fp32 x, fp32 y, fp32 z)		{ glRotatef(Angle, x, y, z); }
void NOpenGL::Scale(const vec3 &v)								{ glScalef(v.x, v.y, v.z); }
void NOpenGL::Scale(fp32 x, fp32 y, fp32 z)						{ glScalef(x, y, z); }

void NOpenGL::PushTransform()									{ glPushMatrix(); }
void NOpenGL::PushProjection()									{ glMatrixMode(GL_PROJECTION); glPushMatrix(); glMatrixMode(GL_MODELVIEW); }
void NOpenGL::PopTransform()									{ glPopMatrix(); }
void NOpenGL::PopProjection()									{ glMatrixMode(GL_PROJECTION); glPopMatrix(); glMatrixMode(GL_MODELVIEW); }

void NOpenGL::SetViewport(int x, int y, int w, int h)			{ glViewport(x, y, w, h); }
void NOpenGL::ResetViewport()									{ glViewport(0, 0, g_Width, g_Height); }

void NOpenGL::SetColor(const vec3 &v)							{ glColor3f(v.x, v.y, v.z); }
void NOpenGL::SetColor(const ivec3 &v)							{ glColor3ub(v.x, v.y, v.z); }
void NOpenGL::SetColor(const ubvec3 &v)							{ glColor3ub(v.x, v.y, v.z); }
void NOpenGL::SetColor(fp32 a, fp32 b, fp32 c)					{ glColor3f(a, b, c); }
void NOpenGL::SetColor(fp32 a, fp32 b, fp32 c, fp32 d)			{ glColor4f(a, b, c, d); }
void NOpenGL::SetColor(int a, int b, int c)						{ glColor3ub(a, b, c); }
void NOpenGL::SetColor(int a, int b, int c, int d)				{ glColor4ub(a, b, c, d); }

void NOpenGL::SetClearColor(fp32 a, fp32 b, fp32 c, fp32 d)		{ glClearColor(a, b, c, d); }

void NOpenGL::SetAlphaTest(bool b)								{ g_pfnSetState[b](GL_ALPHA_TEST); }
void NOpenGL::SetAlphaFunc(int Func, fp32 Ref)					{ glAlphaFunc(Func, Ref); }
void NOpenGL::SetCullFace(bool b)								{ g_pfnSetState[b](GL_CULL_FACE); }
void NOpenGL::SetDepthTest(bool b)								{ g_pfnSetState[b](GL_DEPTH_TEST); }
void NOpenGL::SetDepthMask(bool b)								{ glDepthMask(b); }
void NOpenGL::SetDepthFunc(int Func)							{ glDepthFunc(Func); }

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
