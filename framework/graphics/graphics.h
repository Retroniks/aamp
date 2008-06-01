// ----------------------------------------------------------------
// File: graphics.h
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#ifndef FRAMEWORK_GRAPHICS
#define FRAMEWORK_GRAPHICS

#include <framework/base/base.h>
#include <framework/math/mat4.h>
#include <framework/math/vector2.h>
#include <framework/math/vector3.h>

namespace NFramework
{
	class CImage;
	class CShader;
	class CFramebuffer;

	namespace NGraphics
	{
		enum
		{
			FLAG_FULLSCREEN							= 1,

			CLEAR_COLOR								= 0x4000,
			CLEAR_DEPTH								= 0x0100,
			CLEAR_STENCIL							= 0x0400,

			MATRIXMODE_TEXTURE						= 0x1702,
			MATRIXMODE_PROJECTION					= 0x1701,

			POLYGONMODE_POINT						= 0x1B00,
			POLYGONMODE_LINE						= 0x1B01,
			POLYGONMODE_FILL						= 0x1B02,

			FUNC_NEVER								= 0x0200,
			FUNC_LESS								= 0x0201,
			FUNC_EQUAL								= 0x0202,
			FUNC_LEQUAL								= 0x0203,
			FUNC_GREATER							= 0x0204,
			FUNC_NOT_EQUAL							= 0x0205,
			FUNC_GEQUAL								= 0x0206,
			FUNC_ALWAYS								= 0x0207,

			OP_KEEP									= 0x1E00,
			OP_ZERO									= 0x0,
			OP_REPLACE								= 0x1E01,
			OP_INCREASE								= 0x1E02,
			OP_DECREASE								= 0x1E03,
			OP_INCREASE_WRAP						= 0x8507,
			OP_DECREASE_WRAP						= 0x8508,
			OP_INVERT								= 0x150A,

			ZERO									= 0x0,
			ONE										= 0x1,
			SRC_COLOR								= 0x0300,
			ONE_MINUS_SRC_COLOR						= 0x0301,
			SRC_ALPHA								= 0x0302,
			ONE_MINUS_SRC_ALPHA						= 0x0303,
			DST_ALPHA								= 0x0304,
			ONE_MINUS_DST_ALPHA						= 0x0305,
			DST_COLOR								= 0x0306,
			ONE_MINUS_DST_COLOR						= 0x0307,
			SRC_ALPHA_SATURATE						= 0x0308,
		};

		enum ECull
		{
			CULL_NONE,
			CULL_BACK,
			CULL_FRONT
		};

		enum EPrimitive
		{
			PRIMITIVE_POINTS				= 0x0000,	// From gl.h
			PRIMITIVE_LINES					= 0x0001,	// From gl.h
			PRIMITIVE_LINELOOP				= 0x0002,	// From gl.h
			PRIMITIVE_LINESTRIP				= 0x0003,	// From gl.h
			PRIMITIVE_TRIANGLES				= 0x0004,	// From gl.h
			PRIMITIVE_TRIANGLESTRIP			= 0x0005,	// From gl.h
			PRIMITIVE_TRIANGLEFAN			= 0x0006,	// From gl.h
			PRIMITIVE_QUADS					= 0x0007,	// From gl.h
			PRIMITIVE_QUADSTRIP				= 0x0008,	// From gl.h
		};

		class CContext
		{
		public:
			bool		Create(const char *pName, int Width, int Height, int ColorBits, int DepthBits, int StencilBits, int Flags = 0);
			bool		Destroy();
			void		DumpStates();
			void		SwapBuffers();
			void		Capture(CImage &);

			void		SetShader(int Shader)			{ m_Shader = Shader; }

			bool		GetFullscreen()			const	{ return m_Fullscreen; }
			uint16		GetWidth()				const	{ return m_Width; } 
			uint16		GetHeight()				const	{ return m_Height; }
			uint8		GetColorBufferBits()	const	{ return m_ColorBufferBits; } 
			uint8		GetDepthBufferBits()	const	{ return m_DepthBufferBits; } 
			uint8		GetStencilBufferBits()	const	{ return m_StencilBufferBits; } 
			fp32		GetAspectRatio()		const	{ return fp32(m_Width) / fp32(m_Height); }
			fp32		GetInvAspectRatio()		const	{ return fp32(m_Height) / fp32(m_Width); }
			int			GetShader()				const	{ return m_Shader; }

		private:
			bool		m_Fullscreen;
			uint16		m_Width;
			uint16		m_Height;
			uint8		m_ColorBufferBits;
			uint8		m_DepthBufferBits;
			uint8		m_StencilBufferBits;

			int			m_Shader;
		};

		bool		CreateContext(const char *pName, int Width, int Height, int ColorBits, int DepthBits, int StencilBits, int Flags = 0);
		CContext&	GetContext();

		bool		CheckExtension(const char *pName);
		void		Clear(int);
		void		Finish();
		void		Flush();

		// Framebuffers
		void		SetFramebuffer(const CFramebuffer &);
		void		SetMainFramebuffer();

		// Shaders
		void		SetShader(int Handle);
		void		SetShaderConstant(const char *pName, int Value);
		void		SetShaderConstant(const char *pName, fp32 Value);
		void		SetShaderConstant(const char *pName, const vec2 &Value);
		void		SetShaderConstant(const char *pName, const vec3 &Value);
		void		SetShaderConstant(const char *pName, const mat4 &Value);

		int			GetVertexAttributeHandle(const char *pName);
		void		EnableVertexAttribArray(int Id);
		void		DisableVertexAttribArray(int Id);
		void		SetVertexAttribArray(int Id, const float *pAttribArray, int Size, int Stride = 0);

		// Vertex Arrays
		void		DrawVertexArray(EPrimitive Primitive, int VertexComponents, int VertexCount, const void *pVertexArray, int Stride = 0);
		void		DrawIndexedVertexArray(EPrimitive Primitive, uint16 IndexCount, const uint16 *pIndexBuffer, int VertexComponents, const void *pVertexArray, int Stride = 0);

		// Matrices
		void		EditMatrixMode(int);
		void		RestoreMatrixMode();

		void		LoadMatrix(const mat4 &);
		void		LoadMatrix(const fp32 *);
		void		MultMatrix(const mat4 &);
		void		MultMatrix(const fp32 *);
		void		Translate(const ivec2 &);
		void		Translate(const vec3 &);
		void		Translate(fp32 x, fp32 y, fp32 z);
		void		Rotate(fp32 Angle, const vec3 &Axis);
		void		Rotate(fp32 Angle, fp32 x, fp32 y, fp32 z);
		void		Scale(const vec3 &);
		void		Scale(fp32 x, fp32 y, fp32 z);
		void		LookAt(const vec3 &Origin, const vec3 &Point, const vec3 &Up);

		void		GetModelviewMatrix(fp32 [16]);
		void		GetProjectionMatrix(fp32 [16]);

		void		PushTransform();
		void		PushProjection();
		void		PopTransform();
		void		PopProjection();

		void		LoadIdentityMatrix();
		void		MultPerspectiveProjection(fp32 FOV, fp32 NearClip, fp32 FarClip);
		void		MultPerspectiveProjection(fp32 FOV, fp32 NearClip, fp32 FarClip, fp32 AspectRatio);
		void		MultInfPerspectiveProjection(fp32 FOV, fp32 NearClip);
		void		MultInfPerspectiveProjection(fp32 FOV, fp32 NearClip, fp32 InvAspectRatio);
		void		MultOrthoProjection(fp32 left, fp32 right, fp32 bottom, fp32 top, fp32 near = -1, fp32 far = 1);

		void		QuickLoadPerspectiveProjection(fp32 FOV, fp32 NearClip, fp32 FarClip, fp32 AspectRatio);
		void		QuickLoadPerspectiveProjection(fp32 FOV, fp32 NearClip, fp32 FarClip);
		void		QuickLoadInfPerspectiveProjection(fp32 FOV, fp32 NearClip);
		void		QuickLoadOrthoProjection();
		void		QuickLoadOrthoProjection(fp32 left, fp32 right, fp32 bottom, fp32 top, fp32 near = -1, fp32 far = 1);
		void		QuickLoadPickMatrix(int x, int y, int w, int h);

		// States
		void		SetClearColor(fp32, fp32, fp32, fp32);
		void		SetColorWrite(bool, bool, bool, bool);

		void		SetColor(const vec3 &);
		void		SetColor(const ivec3 &);
		void		SetColor(const ubvec3 &);
		void		SetColor(fp32, fp32, fp32);
		void		SetColor(fp32, fp32, fp32, fp32);
		void		SetColor(int, int, int);
		void		SetColor(int, int, int, int);

		void		SetAlphaTest(bool);
		void		SetAlphaFunc(int Func, fp32 Ref);
		void		SetCullFace(ECull);
		void		SetDepthTest(bool);
		void		SetDepthWrite(bool);
		void		SetDepthFunc(int);

		void		SetClearStencil(int);
		void		SetStencilTest(bool);
		void		SetStencilMask(int);
		void		SetStencilOp(int Fail, int ZFail, int ZPass);
		void		SetStencilOpBack(int Fail, int ZFail, int ZPass);
		void		SetStencilOpFront(int Fail, int ZFail, int ZPass);
		void		SetStencilFunc(int Func, int Ref, int Mask);
		void		SetStencilFunc(int FrontFunc, int BackFunc, int Ref, int Mask);

		void		EnableBlend(int Src, int Dst);
		void		DisableBlend();

		void		SetTextureUnit(int);
		void		SetTexture1D(bool);
		void		SetTexture2D(bool);
		void		SetTexture3D(bool);
		void		SetTextureCube(bool);
		void		SetTextureRect(bool);

		void		PushStates();
		void		PopStates();

		// Misc
		void		SetPointSize(fp32 Size);
		void		SetLineWidth(fp32 Size);
		void		SetPolygonMode(int Mode);
		void		SetViewport(int x, int y, int w, int h);
		void		RestoreViewport();

		void		EnablePolygonOffset(float Factor, float Unit);
		void		DisablePolygonOffset();

		void		EnableScissorTest(int x0, int y0, int x1, int y1);
		void		DisableScissorTest();
			
		void		EnableLineStipple(int Factor, uint16 Pattern);
		void		DisableLineStipple();

		// Selection
		void		BeginSelection(uint BufferSize, uint *pBuffer);
		int			EndSelection();
		void		LoadName(int);

		// Handy Functions
		//  2D
		void		QuickDrawTri(int x0, int y0, int x1, int y1, int x2, int y2);
		void		QuickDrawRect(int x0, int y0, int x1, int y1);
		void		QuickDrawRect(int x0, int y0, int x1, int y1, int u0, int v0, int u1, int v1);
		void		QuickDrawRect(int x0, int y0, int x1, int y1, fp32 u0, fp32 v0, fp32 u1, fp32 v1);
		void		QuickDrawLine(int x0, int y0, int x1, int y1);
		void		QuickDrawPoint(int x, int y);

		//  3D
		void		QuickDrawTri(const vec3 &a, const vec3 &b, const vec3 &c);
		void		QuickDrawQuad(const vec3 &a, const vec3 &b, const vec3 &c, const vec3 &d);
		void		QuickDrawQuad(const fp32 v[4*3], const fp32 uv[4*2]);
		void		QuickDrawLine(const vec3 &a, const vec3 &b);
		void		QuickDrawPoint(const vec3 &p);
		void		DrawBillboard(const vec3 &Position, fp32 Size);

		// Error
		#define CheckError() CheckErrorImpl(__FILE__, __LINE__)

	#ifdef CONF_DEBUG
		bool CheckErrorImpl(const char *pFile, int Line);
	#else
		inline bool	CheckErrorImpl(const char *pFile, int Line) { return true; }
	#endif
	}
}

#endif
