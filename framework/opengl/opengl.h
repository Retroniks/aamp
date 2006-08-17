// ----------------------------------------------------------------
// File: opengl.h
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#ifndef FRAMEWORK_OPENGL
#define FRAMEWORK_OPENGL

#include <foo/base/base.h>
#include <framework/math/vector2.h>
#include <framework/math/vector3.h>

namespace NFoo { class CImage; }

namespace NOpenGL
{
	enum
	{
		EFlag_Fullscreen						= 1,

		EColorBuffer							= 0x4000,
		EDepthBuffer							= 0x0100,
		EStencilBuffer							= 0x0400,

		MATRIXMODE_TEXTURE						= 0x1702,
		MATRIXMODE_PROJECTION					= 0x1701,

		EPolygonMode_Point						= 0x1B00,
		EPolygonMode_Line						= 0x1B01,
		EPolygonMode_Fill						= 0x1B02,

		EFunc_Never								= 0x0200,
		EFunc_Less								= 0x0201,
		EFunc_Equal								= 0x0202,
		EFunc_LEqual							= 0x0203,
		EFunc_Greater							= 0x0204,
		EFunc_NotEqual							= 0x0205,
		EFunc_GEqual							= 0x0206,
		EFunc_Always							= 0x0207,

		EOp_Keep								= 0x1E00,
		EOp_Replace								= 0x1E01,
		EOp_Increase							= 0x1E02,
		EOp_Decrease							= 0x1E03,
		EOp_IncreaseWrap						= 0x8507,
		EOp_DecreaseWrap						= 0x8508,
		EOp_Invert								= 0x150A,

		EZero									= 0x0,
		EOne									= 0x1,
		ESrcColor								= 0x0300,
		EOneMinusSrcColor						= 0x0301,
		ESrcAlpha								= 0x0302,
		EOneMinusSrcAlpha						= 0x0303,
		EDstAlpha								= 0x0304,
		EOneMinusDstAlpha						= 0x0305,
		EDstColor								= 0x0306,
		EOneMinusDstColor						= 0x0307,
		ESrcAlphaSaturate						= 0x0308,
	};

	// Init
	bool	Initialize(int Width, int Height, int ColorBits, int DepthBits, int StencilBits, int Flags = 0);
	bool	Finalize();

	bool	CheckExtension(const int8 *pName);

	int		GetScreenWidth();
	int		GetScreenHeight();
	void	GrabScreenContent(NFoo::CImage &);

	//
	void	ClearBuffers(int);
	void	SwapBuffers();
	void	DumpStates();

	// Matrices
	void	EditMatrixMode(int);
	void	RestoreMatrixMode();

	void	LoadMatrix(const fp32 *);
	void	MultMatrix(const fp32 *);
	void	Translate(const vec3 &);
	void	Translate(fp32 x, fp32 y, fp32 z);
	void	Rotate(fp32 Angle, const vec3 &Axis);
	void	Rotate(fp32 Angle, fp32 x, fp32 y, fp32 z);
	void	Scale(const vec3 &);
	void	Scale(fp32 x, fp32 y, fp32 z);
	void	LookAt(const vec3 &Origin, const vec3 &Point, const vec3 &Up);

	void	GetModelviewMatrix(fp32 [16]);
	void	GetProjectionMatrix(fp32 [16]);

	void	PushTransform();
	void	PushProjection();
	void	PopTransform();
	void	PopProjection();

	void	LoadIdentityMatrix();
	void	MultPerspectiveProjection(fp32 FOV, fp32 NearClip, fp32 FarClip);
	void	MultPerspectiveProjection(fp32 FOV, fp32 NearClip, fp32 FarClip, fp32 AspectRatio);
	void	MultInfPerspectiveProjection(fp32 FOV, fp32 NearClip);
	void	MultInfPerspectiveProjection(fp32 FOV, fp32 NearClip, fp32 InvAspectRatio);
	void	MultOrthoProjection(fp32 left, fp32 right, fp32 bottom, fp32 top);
	void	MultBiasMatrix();

	void	QuickLoadPerspectiveProjection(fp32 FOV, fp32 NearClip, fp32 FarClip, fp32 AspectRatio);
	void	QuickLoadPerspectiveProjection(fp32 FOV, fp32 NearClip, fp32 FarClip);
	void	QuickLoadInfPerspectiveProjection(fp32 FOV, fp32 NearClip);
	void	QuickLoadOrthoProjection();
	void	QuickLoadOrthoProjection(fp32 x, fp32 y, fp32 w, fp32 h);
	void	QuickLoadPickMatrix(int x, int y, int w, int h);

	// States
	void	SetClearColor(fp32, fp32, fp32, fp32);
	void	SetColorMask(bool, bool, bool, bool);

	void	SetColor(const vec3 &);
	void	SetColor(const ivec3 &);
	void	SetColor(const ubvec3 &);
	void	SetColor(fp32, fp32, fp32);
	void	SetColor(fp32, fp32, fp32, fp32);
	void	SetColor(int, int, int);
	void	SetColor(int, int, int, int);

	void	SetAlphaTest(bool);
	void	SetAlphaFunc(int Func, fp32 Ref);
	void	SetCullFace(bool);
	void	SetCullBackFace(bool); // Front or Back
	void	SetDepthTest(bool);
	void	SetDepthMask(bool);
	void	SetDepthFunc(int);

	void	SetStencilTest(bool);
	void	SetStencilOp(int Fail, int ZFail, int ZPass);
	void	SetStencilOpBack(int Fail, int ZFail, int ZPass);
	void	SetStencilOpFront(int Fail, int ZFail, int ZPass);
	void	SetStencilFunc(int Func, int Ref, int Mask);
	void	SetStencilFunc(int FrontFunc, int BackFunc, int Ref, int Mask);

	void	EnableBlend(int Src, int Dst);
	void	DisableBlend();

	void	SetTextureUnit(int);
	void	SetTexture1D(bool);
	void	SetTexture2D(bool);
	void	SetTexture3D(bool);
	void	SetTextureCube(bool);
	void	SetTextureRect(bool);

	void	PushStates();
	void	PopStates();

	// Misc
	void	SetPointSize(fp32 Size);
	void	SetLineWidth(fp32 Size);
	void	SetPolygonMode(int Mode);
	void	SetViewport(int x, int y, int w, int h);
	void	RestoreViewport();

	void	EnableScissorTest(int x0, int y0, int x1, int y1);
	void	DisableScissorTest();
		
	void	EnableLineStipple(int Factor, uint16 Pattern);
	void	DisableLineStipple();

	// Selection
	void	BeginSelection(uintr BufferSize, uintr *pBuffer);
	int		EndSelection();
	void	LoadName(int);

	// Handy Functions
	//  2D
	void	QuickDrawTri(int x0, int y0, int x1, int y1, int x2, int y2);
	void	QuickDrawRect(int x0, int y0, int x1, int y1);
	void	QuickDrawRect(int x0, int y0, int x1, int y1, int u0, int v0, int u1, int v1);
	void	QuickDrawRect(int x0, int y0, int x1, int y1, fp32 u0, fp32 v0, fp32 u1, fp32 v1);
	void	QuickDrawLine(int x0, int y0, int x1, int y1);
	void	QuickDrawPoint(int x, int y);

	//  3D
	void	QuickDrawTri(const vec3 &a, const vec3 &b, const vec3 &c);
	void	QuickDrawQuad(const vec3 &a, const vec3 &b, const vec3 &c, const vec3 &d);
	void	QuickDrawQuad(const fp32 v[4*3], const fp32 uv[4*2]);
	void	QuickDrawLine(const vec3 &a, const vec3 &b);
	void	QuickDrawPoint(const vec3 &p);
	void	DrawBillboard(const vec3 &Position, fp32 Size);

	// Error
	#define CheckError() CheckErrorInternal(__FILE__, __LINE__)
	bool	CheckErrorInternal(const int8 *pFile, int Line);
}

#endif
