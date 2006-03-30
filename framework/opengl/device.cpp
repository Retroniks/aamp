// ----------------------------------------------------------------
// File: device.cpp
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#include <foo/base/math.h>
#include <framework/base/log.h>
#include <framework/math/math.h>
#include <framework/func/string.h>
#include <framework/opengl/glew/glew.h>
#include "device.h"

using namespace NFramework;

namespace NFramework
{
	fp32 aInfPerProj[4][4] =
	{
		{ (1.0f / NFoo::tan(PI / 4.0f)) / (4.0f / 3.0f), 0, 0, 0},
		{ 0, 1.0f / NFoo::tan(PI / 4.0f), 0, 0},
		{ 0, 0, -1, -1},
		{ 0, 0, -2, 0}
	};

	struct SOpenGLState
	{
		const char *m_pName;
		uint32 m_State;
	};

	// Useful OpenGL States
	const SOpenGLState aOpenGLStates[] = {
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
	};

	CDevice *g_pGLDevice = 0;
}

// ----------------------------------------------------------------
// Name:		None
// Description: None
// ----------------------------------------------------------------
CDevice::CDevice()
{
	g_pGLDevice = this;
}

// ----------------------------------------------------------------
// Name:		None
// Description: None
// ----------------------------------------------------------------
CDevice::~CDevice()
{
	Shutdown();
	g_pGLDevice = NULL;
}

// ----------------------------------------------------------------
// Name:		Init
// Description: None
// ----------------------------------------------------------------
bool CDevice::Init(int _Width, int _Height)
{
	glewInit();

	if (!glewIsSupported("GL_ARB_multitexture"))
	{
		CLog::Write("Required extension 'GL_ARB_multitexture' not found\n");
		return false;
	}

	m_DisplayWidth = _Width;
	m_DisplayHeight = _Height;

	// Texture Units
	glGetIntegerv(GL_MAX_TEXTURE_UNITS,&m_TextureUnits);

	// Init
	Texture_SetActiveUnit(0);
	Texture_SetClientActiveUnit(0);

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

	//
	SetFOV(90);
	SetNearClip(1.0f);
	SetFarClip(2048.0f);
	SetPerspectiveProjection();
	ResetViewport();

	//
	m_ProjectionBiasMatrix.k[0][0] = 0.5f;	m_ProjectionBiasMatrix.k[1][0] = 0;		m_ProjectionBiasMatrix.k[2][0] = 0;		m_ProjectionBiasMatrix.k[3][0] = 0.5f;
	m_ProjectionBiasMatrix.k[0][1] = 0;		m_ProjectionBiasMatrix.k[1][1] = 0.5f;	m_ProjectionBiasMatrix.k[2][1] = 0;		m_ProjectionBiasMatrix.k[3][1] = 0.5f;
	m_ProjectionBiasMatrix.k[0][2] = 0;		m_ProjectionBiasMatrix.k[1][2] = 0;		m_ProjectionBiasMatrix.k[2][2] = 0.5f;	m_ProjectionBiasMatrix.k[3][2] = 0.5f;
	m_ProjectionBiasMatrix.k[0][3] = 0;		m_ProjectionBiasMatrix.k[1][3] = 0;		m_ProjectionBiasMatrix.k[2][3] = 0;		m_ProjectionBiasMatrix.k[3][3] = 1.0f;

	return true;
}

// ----------------------------------------------------------------
// Name:		Shutdown
// Description: None
// ----------------------------------------------------------------
void CDevice::Shutdown()
{
	while (m_TextureNames.GetLength())
		Texture_DeleteHandle(m_TextureNames[0]);

	while (m_DisplayLists.GetLength())
		DisplayList_DeleteHandles(m_DisplayLists[0], 1);

	while (m_ShaderObjects.GetLength())
		GLSL_DeleteObject(m_ShaderObjects[0]);

	while (m_ProgramObjects.GetLength())
		GLSL_DeleteObject(m_ProgramObjects[0]);
}

void CDevice::DumpStates()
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

//
bool CDevice::ExtensionSupported(const char *_pStr)
{
	return glewIsSupported(_pStr);
}

//
// Basic
//
void CDevice::ClearBuffers(int _What)
{
	glClear(_What);
}

void CDevice::SetState(int _Target,bool _Enable)
{
	if (_Enable)
		glEnable(_Target);
	else
		glDisable(_Target);
}

bool CDevice::StateEnabled(int _Target)
{
	uint8 Boolean;

	glGetBooleanv(_Target,&Boolean);

	return Boolean != 0;
}

void CDevice::SetAlphaFunc(int _Func, fp32 _v)
{
	glAlphaFunc(_Func,_v);
}

void CDevice::SetBlendFunc(int _Src, int _Dest)
{
	glBlendFunc(_Src,_Dest);
}

void CDevice::SetDepthFunc(int _Func)
{
	glDepthFunc(_Func);
}

void CDevice::SetPointSize(fp32 _Size)
{
	glPointSize(_Size);
}

void CDevice::SetLineWidth(fp32 _Width)
{
	glLineWidth(_Width);
}

void CDevice::SetClearColor(fp32 _,fp32 _g,fp32 _b,fp32 _a)
{
	glClearColor(_,_g,_b,_a);
}

void CDevice::PointParameter(int _PName,fp32 _Param)
{
	glPointParameterfARB(_PName,_Param);
}

void CDevice::PointParameter(int _PName, const fp32 *_pParams)
{
	glPointParameterfvARB(_PName, (fp32 *)_pParams);
}

void CDevice::ReadPixels(int _x, int _y, int _Width, int _Height, int _Format, int _Type,void *_pData)
{
	glReadPixels(_x,_y,_Width,_Height,_Format,_Type,_pData);
}

vec3 CDevice::Project(const vec3 &_V)
{
	static fp64 Coords[3];
	static fp64 M[16],P[16];
	static int V[4];

	glGetDoublev(GL_MODELVIEW_MATRIX,M);
	glGetDoublev(GL_PROJECTION_MATRIX,P);
	glGetIntegerv(GL_VIEWPORT,V);

#ifdef FOO_MODE_DEBUG
	if (!gluProject(_V.x,_V.y,_V.z,M,P,V,&Coords[0],&Coords[1],&Coords[2]))
		NFoo::DebugBreak();
#else
	gluProject(_V.x,_V.y,_V.z,M,P,V,&Coords[0],&Coords[1],&Coords[2]);
#endif

	return vec3((fp32)Coords[0],(fp32)Coords[1],(fp32)Coords[2]);
}

void CDevice::Translate(const vec3 &_Position)
{
	glTranslatef(_Position.x,_Position.y,_Position.z);
}

void CDevice::Translate(fp32 _x,fp32 _y,fp32 _z)
{
	glTranslatef(_x,_y,_z);
}

void CDevice::Translate(int _x,int _y,int _z)
{
	glTranslatef((fp32)_x,(fp32)_y,(fp32)_z);
}

void CDevice::Rotate(fp32 _Degrees,fp32 _x,fp32 _y,fp32 _z)
{
	glRotatef(_Degrees,_x,_y,_z);
}

void CDevice::Scale(fp32 _x,fp32 _y,fp32 _z)
{
	glScalef(_x,_y,_z);
}

void CDevice::MatrixMode(int _MatrixMode)
{
	glMatrixMode(_MatrixMode);
}

void CDevice::LoadMatrix(const fp32 *_pMatrix)
{
	glLoadMatrixf(_pMatrix);
}

void CDevice::MultMatrix(const fp32 *_pMatrix)
{
	glMultMatrixf(_pMatrix);
}

void CDevice::LoadIdentityMatrix()
{
	glLoadIdentity();
}

void CDevice::PushMatrix()
{
	glPushMatrix();
}

void CDevice::PopMatrix()
{
	glPopMatrix();
}

void CDevice::SetPerspectiveMatrix(fp32 _FOV, fp32 _Aspect, fp32 _Near, fp32 _Far)
{
	gluPerspective(_FOV,_Aspect,_Near,_Far);
}

void CDevice::PushAttrib(int _Target)
{
	glPushAttrib(_Target);
}

void CDevice::PopAttrib()
{
	glPopAttrib();
}

void CDevice::SetColorMask(bool _,bool _g,bool _b,bool _a)
{
	glColorMask(_,_g,_b,_a);
}

void CDevice::SetDepthMask(bool _M)
{
	glDepthMask(_M);
}

void CDevice::SetStencilMask(uintr _Mask)
{
	glStencilMask(_Mask);
}

void CDevice::SetStencilFunc(int _Func, int _Ref,uintr _Mask)
{
	glStencilFunc(_Func,_Ref,_Mask);
}

void CDevice::SetStencilOp(int _Fail, int _ZFail, int _ZPass)
{
	glStencilOp(_Fail,_ZFail,_ZPass);
}

void CDevice::SetCullFace(int _a)
{
	glCullFace(_a);
}

void CDevice::SetViewportRaw(int _x, int _y, int _w, int _h)
{
	glViewport(_x,_y,_w,_h);
}

void CDevice::SetPolygonMode(int _a, int _b)
{
	glPolygonMode(_a,_b);
}

//
// Texturing
//
uintr CDevice::Texture_CreateHandle()
{
	uintr Handle;
	glGenTextures(1,&Handle);

	m_TextureNames.InsertLast(Handle);

	return Handle;
}

void CDevice::Texture_DeleteHandle(uintr _Handle)
{
	if (m_TextureNames.EraseElement(_Handle))
		glDeleteTextures(1,&_Handle);	
}

void CDevice::Texture_Bind(int _Target,uintr _hTexture)
{
	glBindTexture(_Target,_hTexture);
}

void CDevice::Texture_Create2D(int _Target, int _InternalFormat, int _Format, int _Size, int _Width, int _Height, const void *_pData)
{
	glTexImage2D(_Target, 0, _InternalFormat, _Width, _Height, 0, _Format, _Size, _pData);
}

void CDevice::Texture_Create2DMipmap(int _Target, int _InternalFormat, int _Format, int _Size, int _Width, int _Height,const void *_pData)
{
	gluBuild2DMipmaps(_Target, _InternalFormat, _Width, _Height, _Format,_Size, _pData);
}

void CDevice::Texture_Create3D(int _Target, int _InternalFormat, int _Format, int _Size, int _Width, int _Height, int _Depth, const void *_pData)
{
	glTexImage3DEXT(_Target, 0, _InternalFormat, _Width, _Height, _Depth, 0, _Format, _Size, _pData);
}

void CDevice::Texture_Parameter(int _Target, int _PName, int _Param)
{
	glTexParameteri(_Target,_PName,_Param);
}

void CDevice::Texture_Parameter(int _Target, int _PName,fp32 _Param)
{
	glTexParameterf(_Target,_PName,_Param);
}

void CDevice::Texture_Env(int _Target, int _PName, int _Param)
{
	glTexEnvi(_Target,_PName,_Param);
}

void CDevice::Texture_CopyImage2D(int Target, int InternalFormat, int x, int y, int Width, int Height)
{
	glCopyTexImage2D(Target, 0, InternalFormat, x, y, Width, Height, 0);
}

void CDevice::Texture_SetActiveUnit(uint8 _ID)
{
	glActiveTextureARB(GL_TEXTURE0 + _ID);
}

void CDevice::Texture_SetClientActiveUnit(uint8 _ID)
{
	glClientActiveTextureARB(GL_TEXTURE0 + _ID);
}

//
//
//
void CDevice::Begin(int _Primitive)
{
	glBegin(_Primitive);
}

void CDevice::End()
{
	glEnd();
}

void CDevice::Flush()
{
	glFlush();
}

void CDevice::SetColor(fp32 _,fp32 _g,fp32 _b)
{
	glColor3f(_,_g,_b);
}

void CDevice::SetColor(fp32 _,fp32 _g,fp32 _b,fp32 _a)
{
	glColor4f(_,_g,_b,_a);
}

void CDevice::SetColor(int _, int _g, int _b)
{
	glColor3ub(_,_g,_b);
}

void CDevice::SetColor(int _, int _g, int _b, int _a)
{
	glColor4ub(_,_g,_b,_a);
}

void CDevice::SetColor(const vec3i &_Color)
{
	glColor3ub(_Color.x,_Color.y,_Color.z);
}

void CDevice::SetColor(const vec3 &_Color)
{
	glColor3f(_Color.x,_Color.y,_Color.z);
}

void CDevice::Vertex(const vec2 &_Vertex)
{
	glVertex2f(_Vertex.x,_Vertex.y);
}

void CDevice::Vertex(const vec3 &_Vertex)
{
	glVertex3f(_Vertex.x,_Vertex.y,_Vertex.z);
}

void CDevice::Vertex(const vec2i &_Vertex)
{
	glVertex2i(_Vertex.x,_Vertex.y);
}

void CDevice::Vertex(const vec3i &_Vertex)
{
	glVertex3i(_Vertex.x,_Vertex.y,_Vertex.z);
}

void CDevice::Vertex(fp32 _x,fp32 _y)
{
	glVertex2f(_x,_y);
}

void CDevice::Vertex(fp32 _x,fp32 _y,fp32 _z)
{
	glVertex3f(_x,_y,_z);
}

void CDevice::Vertex(fp32 _x,fp32 _y,fp32 _z,fp32 _w)
{
	glVertex4f(_x,_y,_z,_w);
}

void CDevice::Vertex(int _x, int _y)
{
	glVertex2i(_x,_y);
}

void CDevice::Vertex(int _x, int _y, int _z)
{
	glVertex3i(_x,_y,_z);
}

void CDevice::Vertex(int _x, int _y, int _z, int _w)
{
	glVertex4i(_x,_y,_z,_w);
}

void CDevice::Normal(const vec3 &_Normal)
{
	glNormal3f(_Normal.x,_Normal.y,_Normal.z);
}

void CDevice::TexCoord(uint8 _TextureUnit,const vec2i &_TexCoord)
{
	glMultiTexCoord2iARB(GL_TEXTURE0 + _TextureUnit,_TexCoord.x,_TexCoord.y);
}

void CDevice::TexCoord(uint8 _TextureUnit,const vec2 &_TexCoord)
{
	glMultiTexCoord2fARB(GL_TEXTURE0 + _TextureUnit,_TexCoord.x,_TexCoord.y);
}

void CDevice::TexCoord(uint8 _TextureUnit,const vec3 &_TexCoord)
{
	glMultiTexCoord3fARB(GL_TEXTURE0 + _TextureUnit,_TexCoord.x,_TexCoord.y,_TexCoord.z);
}

void CDevice::TexCoord(uint8 _TextureUnit,const vec4 &_TexCoord)
{
	glMultiTexCoord4fARB(GL_TEXTURE0 + _TextureUnit,_TexCoord.x,_TexCoord.y,_TexCoord.z,_TexCoord.w);
}

void CDevice::TexCoord(uint8 _TextureUnit, int _u, int _v)
{
	glMultiTexCoord2iARB(GL_TEXTURE0 + _TextureUnit,_u,_v);
}

void CDevice::TexCoord(uint8 _TextureUnit,fp32 _u,fp32 _v)
{
	glMultiTexCoord2fARB(GL_TEXTURE0 + _TextureUnit,_u,_v);
}

void CDevice::TexCoord(uint8 _TextureUnit,fp32 _u,fp32 _v,fp32 _w)
{
	glMultiTexCoord3fARB(GL_TEXTURE0 + _TextureUnit,_u,_v,_w);
}

void CDevice::LookAt(const vec3 &_Position,const vec3 &_ViewPoint,const vec3 &_Up)
{
	gluLookAt(_Position.x,_Position.y,_Position.z,_ViewPoint.x,_ViewPoint.y,_ViewPoint.z,_Up.x,_Up.y,_Up.z);
}

const char* CDevice::NameString()
{
	return (const char *)glGetString(GL_RENDERER);
}

const char* CDevice::VendorString()
{
	return (const char *)glGetString(GL_VENDOR);
}

const char* CDevice::VersionString()
{
	return (const char *)glGetString(GL_VERSION);
}

const char* CDevice::ExtensionString()
{
	return (const char *)glGetString(GL_EXTENSIONS);
}

const char* CDevice::ShadingLanguageVersionString()
{
	return (const char *)glGetString(EShadingLanguageVersion);
}

//
// Display Lists
//
uintr CDevice::DisplayList_CreateHandles(uint16 _Num)
{
	uintr Handle = glGenLists(_Num);
	
	for (int i = 0; i < _Num; i++)
		m_DisplayLists.InsertLast(Handle + i);

    return Handle;
}

void CDevice::DisplayList_DeleteHandles(uintr _Handle, uint16 _Num)
{
	for (int i = 0; i < _Num; i++)
		m_DisplayLists.EraseElement(_Handle + i);

	glDeleteLists(_Handle, _Num);
}

void CDevice::DisplayList_New(uintr _Handle)
{
	glNewList(_Handle,GL_COMPILE);
}

void CDevice::DisplayList_End()
{
	glEndList();
}

void CDevice::DisplayList_SetBase(int _Base)
{
	glListBase(_Base);
}

void CDevice::DisplayList_Call(uintr _List)
{
	glCallList(_List);
}

void CDevice::DisplayList_Call(uintr _n,uintr _Type,const void *_pData)
{
	glCallLists(_n,_Type,_pData);
}

//
// Vertex Arrays
//
void CDevice::VA_DrawArray(int _Mode, int _Count)
{
	glDrawArrays(_Mode,0,_Count);
}

void CDevice::VA_DrawElements(int _Mode, int _Type, int _Count,const void *_pPointer)
{
	glDrawElements(_Mode,_Count,_Type,_pPointer);
}

void CDevice::VA_MultiDrawArray(int _Mode, int *_pFirst, int *_pCount, int _PrimCount)
{
	glMultiDrawArraysEXT(_Mode,_pFirst,_pCount,_PrimCount);
}

void CDevice::VA_MultiDrawElements(int _Mode, int _Type, int *_pCount,const void **_pIndices, int _PrimCount)
{
	glMultiDrawElementsEXT(_Mode,_pCount,_Type,_pIndices,_PrimCount);
}

void CDevice::VA_VertexPointer(int _Size, int _Type,const void *_pPointer)
{
	glVertexPointer(_Size,_Type,0,_pPointer);
}

void CDevice::VA_VertexPointer(int _Size, int _Type, int _Stride,const void *_pPointer)
{
	glVertexPointer(_Size,_Type,_Stride,_pPointer);
}

void CDevice::VA_NormalPointer(int _Type,const void *_pPointer)
{
	glNormalPointer(_Type,0,_pPointer);
}

void CDevice::VA_NormalPointer(int _Type, int _Stride,const void *_pPointer)
{
	glNormalPointer(_Type,_Stride,_pPointer);
}

void CDevice::VA_TexCoordPointer(int _Size, int _Type,const void *_pPointer)
{
	glTexCoordPointer(_Size,_Type,0,_pPointer);
}

void CDevice::VA_TexCoordPointer(int _Size, int _Type, int _Stride,const void *_pPointer)
{
	glTexCoordPointer(_Size,_Type,_Stride,_pPointer);
}

void CDevice::VA_ColorPointer(int _Size, int _Type,const void *_pPointer)
{
	glColorPointer(_Size,_Type,0,_pPointer);
}

void CDevice::VA_ColorPointer(int _Size, int _Type, int _Stride,const void *_pPointer)
{
	glColorPointer(_Size,_Type,_Stride,_pPointer);
}

void CDevice::VA_LockVertexArrays(uintr _First,uintr _Last)
{
	glLockArraysEXT(_First,_Last);
}

void CDevice::VA_EnableClientState(uintr _What)
{
	glEnableClientState(_What);
}

void CDevice::VA_DisableClientState(uintr _What)
{
	glDisableClientState(_What);
}

void CDevice::VA_EnableVertexArray()
{
	glEnableClientState(GL_VERTEX_ARRAY);
}

void CDevice::VA_DisableVertexArray()
{
	glDisableClientState(GL_VERTEX_ARRAY);
}

void CDevice::VA_EnableNormalArray()
{
	glEnableClientState(GL_NORMAL_ARRAY);
}

void CDevice::VA_DisableNormalArray()
{
	glDisableClientState(GL_NORMAL_ARRAY);
}

void CDevice::VA_EnableTexCoordArray()
{
	glEnableClientState(GL_TEXTURE_COORD_ARRAY);
}

void CDevice::VA_DisableTexCoordArray()
{
	glDisableClientState(GL_TEXTURE_COORD_ARRAY);
}

void CDevice::VA_EnableColorArray()
{
	glEnableClientState(GL_COLOR_ARRAY);
}

void CDevice::VA_DisableColorArray()
{
	glDisableClientState(GL_COLOR_ARRAY);
}

void CDevice::VA_UnlockVertexArrays()
{
	glUnlockArraysEXT();
}

//
// VBO
//
void CDevice::VBO_Create(uintr *_pHandle)
{
//	glGenBuffersARB(1,_pHandle);
}

void CDevice::VBO_Delete(uintr *_pHandle)
{
//	glDeleteBuffersARB(1,_pHandle);
}

void CDevice::VBO_Bind(uintr _Handle)
{
//	glBindBufferARB(EVBOArrayBuffer,_Handle);
}

void CDevice::VBO_BufferData(const void *_pData,uintr _Size)
{
//	glBufferDataARB(EVBOArrayBuffer,_Size,_pData,EVBOStaticDraw);
}

//
// Occlusion Query
//
void CDevice::OQ_CreateHandles(int _Num,uintr *_pQueries)
{
	glGenQueriesARB(_Num,_pQueries);
}

void CDevice::OQ_DeleteHandles(int _Num,const uintr *_pQueries)
{
	glDeleteQueriesARB(_Num,_pQueries);
}

void CDevice::OQ_BeginQuery(int _a,uintr _b)
{
	glBeginQueryARB(_a,_b);
}

void CDevice::OQ_EndQuery(int _a)
{
	glEndQueryARB(_a);
}

void CDevice::OQ_GetQuery(int _a, int _b, int *_c)
{
	glGetQueryivARB(_a,_b,_c);
}

void CDevice::OQ_GetQueryObject(uintr _a, int _b, int *_c)
{
	glGetQueryObjectivARB(_a,_b,_c);
}

void CDevice::OQ_GetQueryObject(uintr _a, int _b,uintr *_c)
{
	glGetQueryObjectuivARB(_a,_b,_c);
}

//
// GLSL
//
uintr CDevice::GLSL_CreateProgramObject()
{
	uintr Object = glCreateProgramObjectARB();
	m_ProgramObjects.InsertLast(Object);
	return Object;
}

uintr CDevice::GLSL_CreateShaderObject(uintr _Type)
{
	uintr Object = glCreateShaderObjectARB(_Type);
	m_ShaderObjects.InsertLast(Object);
	return Object;
}

void CDevice::GLSL_DeleteObject(uintr _hObject)
{
	int d = 0;

	if (m_ShaderObjects.EraseElement(_hObject))
	{
		glDeleteObjectARB(_hObject);
		d++;
	}

	if (m_ProgramObjects.EraseElement(_hObject))
	{
		glDeleteObjectARB(_hObject);
		d++;
	}

	Assert(d != 2);
}

void CDevice::GLSL_GetObjectParameter(uintr _hShader,uintr _What, int &_Result)
{
	glGetObjectParameterivARB(_hShader,_What,&_Result);
}

void CDevice::GLSL_GetInfoLog(uintr _hShader,uintr _Length,char *_pLog)
{
	glGetInfoLogARB(_hShader,_Length,NULL,_pLog);
}

void CDevice::GLSL_UseProgramObject(uintr _hProgram)
{
	glUseProgramObjectARB(_hProgram);
}

void CDevice::GLSL_AttachObject(uintr _hProgram,uintr _hShader)
{
	glAttachObjectARB(_hProgram,_hShader);
}

void CDevice::GLSL_ShaderSource(uintr _hShader, int _Length,const char *_pSource)
{
	glShaderSourceARB(_hShader,1,&_pSource,&_Length);
}

int CDevice::GLSL_CompilerShader(uintr _hShader)
{
	int Result;

	glCompileShaderARB(_hShader);
	GLSL_GetObjectParameter(_hShader, EObjectCompileStatus, Result);

	return Result;
}

int CDevice::GLSL_LinkProgram(uintr _hProgram)
{
	int Result;

	glLinkProgramARB(_hProgram);
	GLSL_GetObjectParameter(_hProgram,EObjectLinkStatus,Result);

	return Result;
}

int CDevice::GLSL_GetUniformLocation(uintr _hParam,const char *_pName)
{
	return glGetUniformLocationARB(_hParam,_pName);
}

void CDevice::GLSL_SetUniform(int _hParam, int _Value)
{
	glUniform1iARB(_hParam,_Value);
}

void CDevice::GLSL_SetUniform(int _hParam,fp32 _Value)
{
	glUniform1fARB(_hParam,_Value);
}

void CDevice::GLSL_SetUniform(int _hParam,const vec2 &_V)
{
	glUniform2fARB(_hParam,_V.x,_V.y);
}

void CDevice::GLSL_SetUniform(int _hParam,const vec3 &_V)
{
	glUniform3fARB(_hParam,_V.x,_V.y,_V.z);
}

void CDevice::GLSL_SetUniform(int _hParam,const mat3 &_M,bool _Transpose)
{
	static fp32 k[3][3];
	k[0][0] = _M[0][0];
	k[1][0] = _M[1][0];
	k[2][0] = _M[2][0];
	k[0][1] = _M[0][1];
	k[1][1] = _M[1][1];
	k[2][1] = _M[2][1];
	k[0][2] = _M[0][2];
	k[1][2] = _M[1][2];
	k[2][2] = _M[2][2];

	glUniformMatrix3fvARB(_hParam,1,_Transpose,&k[0][0]);
}

void CDevice::GLSL_SetUniform(int _hParam,const mat4 &_M,bool _Transpose)
{
	glUniformMatrix4fvARB(_hParam,1,_Transpose,_M.GetPointer());
}


void CDevice::SetStencilFuncSeparate(int _FrontFunc, int _BackFunc, int _Ref, int _Mask)
{
	glStencilFuncSeparate(_FrontFunc,_BackFunc,_Ref,_Mask);
}

void CDevice::SetStencilOpSeparate(int _Face, int _Fail, int _ZFail, int _ZPass)
{
	glStencilOpSeparate(_Face,_Fail,_ZFail,_ZPass);
}

// ----------------------------------------------------------------
// Name:		UpdateMatrices
// Description: None
// ----------------------------------------------------------------
void CDevice::UpdateMatrices()
{
	glGetFloatv(GL_MODELVIEW_MATRIX,m_ModelviewMatrix);
	glGetFloatv(GL_PROJECTION_MATRIX,m_ProjectionMatrix);
}

void CDevice::LoadProjectionBiasMatrix()
{
	glLoadMatrixf(m_ProjectionBiasMatrix.GetPointer());
}

// ----------------------------------------------------------------
// Name:		SetFOV
// Description: None
// ----------------------------------------------------------------
void CDevice::SetFOV(int _FOV)
{
	m_FOV = _FOV;

	fp32 InvAspect = (fp32)m_DisplayHeight / (fp32)m_DisplayWidth;
	fp32 f = 1.0f / NFoo::tan(NMath::DegToRad(m_FOV) * 0.5f);

	aInfPerProj[0][0] = f * InvAspect;
	aInfPerProj[1][1] = f;
}

// ----------------------------------------------------------------
// Name:		SetNearClip
// Description: None
// ----------------------------------------------------------------
void CDevice::SetNearClip(fp32 v)
{
	m_NearClip = v;
	aInfPerProj[3][2] = -v;
}

// ----------------------------------------------------------------
// Name:		SetFarClip
// Description: None
// ----------------------------------------------------------------
void CDevice::SetFarClip(fp32 v)
{
	m_FarClip = v;
}

// ----------------------------------------------------------------
// Name:		SetViewport
// Description: None
// ----------------------------------------------------------------
void CDevice::SetViewport(int _x, int _y, int _Width, int _Height)
{
	m_ViewportWidth  = _Width;
	m_ViewportHeight = _Height;

	glViewport(_x,m_DisplayHeight - _Height - _y,_Width,_Height);

//	SetCurrentProjection();
}

// ----------------------------------------------------------------
// Name:		ResetViewport
// Description: None
// ----------------------------------------------------------------
void CDevice::ResetViewport()
{
	m_ViewportWidth  = m_DisplayWidth;
	m_ViewportHeight = m_DisplayHeight;

	glViewport(0, 0, m_ViewportWidth, m_ViewportHeight);
}

// ----------------------------------------------------------------
// Name:		SetClipRegion
// Description: None
// ----------------------------------------------------------------
void CDevice::SetClipRegion(int _x, int _y, int _Width, int _Height)
{
	//glScissor(_x,m_DisplayHeight - _Height - _y,_Width,_Height);
	glScissor(_x, _y, _Width, _Height);
	glEnable(GL_SCISSOR_TEST);
}

// ----------------------------------------------------------------
// Name:		DisableClipRegion
// Description: None
// ----------------------------------------------------------------
void CDevice::DisableClipRegion()
{
	glDisable(GL_SCISSOR_TEST);
}

// ----------------------------------------------------------------
// Name:		SetCurrentProjection
// Description: None
// ----------------------------------------------------------------
void CDevice::SetCurrentProjection()
{
	switch (m_CurrentProjection)
	{
		case EProjection_Ortho:
			SetOrthoProjection();
			break;

		case EProjection_Perspective:
			SetPerspectiveProjection();
			break;

		case EProjection_InfPerspective:
			SetInfinityPerspectiveProjection();
			break;
	}
}

// ----------------------------------------------------------------
// Name:		SetPerspectiveProjection
// Description: None
// ----------------------------------------------------------------
void CDevice::SetPerspectiveProjection()
{
	m_CurrentProjection = EProjection_Perspective;

	glMatrixMode(GL_PROJECTION);
	glLoadIdentity();
	gluPerspective(m_FOV,(fp32)m_ViewportWidth / (fp32)m_ViewportHeight, m_NearClip, m_FarClip);
	glMatrixMode(GL_MODELVIEW);
}

// ----------------------------------------------------------------
// Name:		SetInfinityPerspectiveProjection
// Description: None
// ----------------------------------------------------------------
void CDevice::SetInfinityPerspectiveProjection()
{
	m_CurrentProjection = EProjection_InfPerspective;

	glMatrixMode(GL_PROJECTION);
	glLoadMatrixf(&aInfPerProj[0][0]);
	glMatrixMode(GL_MODELVIEW);
}

// ----------------------------------------------------------------
// Name:		SetOrthoProjection
// Description: None
// ----------------------------------------------------------------
void CDevice::SetOrthoProjection()
{
	m_CurrentProjection = EProjection_Ortho;

	glMatrixMode(GL_PROJECTION);
	glLoadIdentity();
	gluOrtho2D(0, m_DisplayWidth, m_DisplayHeight, 0);
	glMatrixMode(GL_MODELVIEW);
	glLoadIdentity();
}

// ----------------------------------------------------------------
// Name:		SetNormOrthoProjection
// Description: None
// ----------------------------------------------------------------
void CDevice::SetNormOrthoProjection()
{
	m_CurrentProjection = EProjection_Ortho;

	glMatrixMode(GL_PROJECTION);
	glLoadIdentity();
	gluOrtho2D(0,1,1,0);
	glMatrixMode(GL_MODELVIEW);
	glLoadIdentity();
}

// ----------------------------------------------------------------
// Name:		SwitchToOrtho
// Description: None
// ----------------------------------------------------------------
void CDevice::SwitchToOrtho()
{
	m_PrevProjection = m_CurrentProjection;
	m_CurrentProjection = EProjection_Ortho;

	glMatrixMode(GL_PROJECTION);
	glPushMatrix();
	glLoadIdentity();
	gluOrtho2D(0, m_DisplayWidth, m_DisplayHeight, 0);
	glMatrixMode(GL_MODELVIEW);
	glPushMatrix();
	glLoadIdentity();
}

// ----------------------------------------------------------------
// Name:		SwitchToOrtho
// Description: None
// ----------------------------------------------------------------
void CDevice::SwitchToOrtho(int w, int h)
{
	m_PrevProjection = m_CurrentProjection;
	m_CurrentProjection = EProjection_Ortho;

	glMatrixMode(GL_PROJECTION);
	glPushMatrix();
	glLoadIdentity();
	gluOrtho2D(0, w, h, 0);
	glMatrixMode(GL_MODELVIEW);
	glPushMatrix();
	glLoadIdentity();
}

// ----------------------------------------------------------------
// Name:		SwitchToNormOrtho
// Description: None
// ----------------------------------------------------------------
void CDevice::SwitchToNormOrtho()
{
	m_PrevProjection = m_CurrentProjection;
	m_CurrentProjection = EProjection_Ortho;

	glMatrixMode(GL_PROJECTION);
	glPushMatrix();
	glLoadIdentity();
	gluOrtho2D(0,1,1,0);
	glMatrixMode(GL_MODELVIEW);
	glPushMatrix();
	glLoadIdentity();
}

// ----------------------------------------------------------------
// Name:		PopProjection
// Description: None
// ----------------------------------------------------------------
void CDevice::PopProjection()
{
	m_CurrentProjection = m_PrevProjection;

	glPopMatrix();
	glMatrixMode(GL_PROJECTION);
	glPopMatrix();
	glMatrixMode(GL_MODELVIEW);
}
