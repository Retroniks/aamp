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

namespace NOpenGL
{
	enum
	{
		EFlag_Fullscreen						= 1,

		EColorBuffer							= 0x00004000,
		EDepthBuffer							= 0x00000100,
		EStencilBuffer							= 0x00000400,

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

	//
	void	ClearBuffers(int);
	void	SwapBuffers();
	void	DumpStates();

	// Matrices
	void	LoadMatrix(fp32 *);
	void	MultMatrix(fp32 *);
	void	Translate(const vec3 &);
	void	Translate(fp32 x, fp32 y, fp32 z);
	void	Rotate(fp32 Angle, const vec3 &Axis);
	void	Rotate(fp32 Angle, fp32 x, fp32 y, fp32 z);
	void	Scale(const vec3 &);
	void	Scale(fp32 x, fp32 y, fp32 z);

	void	LoadPerspectiveProjection(fp32 FOV, fp32 NearClip, fp32 FarClip);
	void	LoadPerspectiveProjection(fp32 FOV, fp32 NearClip, fp32 FarClip, fp32 AspectRatio);
	void	LoadInfPerspectiveProjection(fp32 FOV, fp32 NearClip, fp32 FarClip);
	void	LoadInfPerspectiveProjection(fp32 FOV, fp32 NearClip, fp32 FarClip, fp32 InvAspectRatio);
	void	LoadOrthoProjection();
	void	LoadOrthoProjection(fp32 x, fp32 y, fp32 w, fp32 h);

	void	PushTransform();
	void	PushProjection();
	void	PopTransform();
	void	PopProjection();

	// States
	void	SetColor(const vec3 &);
	void	SetColor(const vec3i &);
	void	SetColor(const vec3ub &);
	void	SetColor(fp32, fp32, fp32);
	void	SetColor(fp32, fp32, fp32, fp32);
	void	SetColor(int, int, int);
	void	SetColor(int, int, int, int);

	void	SetClearColor(fp32, fp32, fp32, fp32);

	void	SetAlphaTest(bool);
	void	SetAlphaFunc(int Func, fp32 Ref);
	void	SetCullFace(bool);
	void	SetDepthTest(bool);
	void	SetDepthMask(bool);
	void	SetDepthFunc(int);

	void	EnableBlend(int Src, int Dst);
	void	DisableBlend();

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
	void	ResetViewport();

	void	EnableLineStipple(int Factor, uint16 Pattern);
	void	DisableLineStipple();

	// Handy Functions
	void	QuickDrawTri();
	void	QuickDrawQuad(const vec2 aVertices[4], const vec2 aUV[4]);
	void	QuickDrawQuad(const vec2i aVertices[4], const vec2 aUV[4]);
	void	QuickDrawLine();
}

#endif
