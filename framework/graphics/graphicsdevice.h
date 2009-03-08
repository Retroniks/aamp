// ----------------------------------------------------------------
// File: graphicsdevice.h
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#ifndef FRAMEWORK_GRAPHICSDEVICE
#define FRAMEWORK_GRAPHICSDEVICE

#include <framework/base/base.h>
#include <framework/base/signal.h>
#include <framework/math/vec2.h>
#include <framework/math/vec3.h>
#include <framework/math/vec4.h>

class mat4;

namespace NFramework
{
	class CImage;
	class CShader;
	class CFramebuffer;

	namespace NGraphicsKit
	{
		// Flags
		enum EFlag
		{
			FLAG_FULLSCREEN							= 1,
		};

		// Known vendors
		enum EVendor
		{
			VENDOR_ATI,
			VENDOR_NVIDIA,
			VENDOR_OTHER
		};

		// Clear
		enum EClear
		{
			CLEAR_COLOR								= 0x4000,
			CLEAR_DEPTH								= 0x0100,
			CLEAR_STENCIL							= 0x0400
		};

		// Face culling
		enum ECullFace
		{
			CULLFACE_NONE,
			CULLFACE_BACK,
			CULLFACE_FRONT
		};

		// Color formats
		enum EColorFormat
		{
			FORMAT_UNDEFINED					= 0,

			// Color Integer Formats
			FORMAT_LUMINANCE8					= 0x8040,						// GL_LUMINANCE8
			FORMAT_RGB8							= 0x8051,						// GL_RGB8
			FORMAT_RGBA8						= 0x8058,						// GL_RGBA8
			FORMAT_RGB10_A2						= 0x8059,						// GL_RGB10_A2

			// Color Float Formats
			FORMAT_LUMINANCE16F					= 0x881E,						// GL_LUMINANCE16F_ARB
			FORMAT_LUMINANCE32F					= 0x8818,						// GL_LUMINANCE32F_ARB
			FORMAT_RGB16F						= 0x881B,						// GL_RGB16F_ARB
			FORMAT_RGB32F						= 0x8815,						// GL_RGB32F_ARB
			FORMAT_RGBA16F						= 0x881A,						// GL_RGBA16F_ARB
			FORMAT_RGBA32F						= 0x8814						// GL_RGBA32F_ARB
		};

		// Depth formats
		enum EDepthFormat
		{
			FORMAT_UNDEFINED_DEPTH				= 0,
			FORMAT_DEPTH16						= 0x81A5,						// GL_DEPTH_COMPONENT16
			FORMAT_DEPTH24						= 0x81A6,						// GL_DEPTH_COMPONENT24
			FORMAT_DEPTH32						= 0x81A7,						// GL_DEPTH_COMPONENT32
			FORMAT_DEPTH24_STENCIL8				= 0x88F0						// GL_DEPTH24_STENCIL8_EXT
		};

		// Texture filter
		enum ETextureFilter
		{
			FILTER_NEAREST						= 0x2600,
			FILTER_NEAREST_MIPMAP				= 0x2700,
			FILTER_LINEAR						= 0x2601,
			FILTER_LINEAR_MIPMAP				= 0x2703
		};

		// Primtivies
		enum EPrimitive
		{
			PRIMITIVE_POINTS						= 0x0000,
			PRIMITIVE_LINES							= 0x0001,
			PRIMITIVE_LINELOOP						= 0x0002,
			PRIMITIVE_LINESTRIP						= 0x0003,
			PRIMITIVE_TRIANGLES						= 0x0004,
			PRIMITIVE_TRIANGLESTRIP					= 0x0005,
			PRIMITIVE_TRIANGLEFAN					= 0x0006,
			PRIMITIVE_QUADS							= 0x0007,
			PRIMITIVE_QUADSTRIP						= 0x0008
		};

		// Polygon mode
		enum EPolygonMode
		{
			POLYGONMODE_POINT						= 0x1B00,
			POLYGONMODE_LINE						= 0x1B01,
			POLYGONMODE_FILL						= 0x1B02
		};

		// Alpha function
		enum EAlphaFunc
		{
			ALPHAFUNC_NEVER							= 0x0200,
			ALPHAFUNC_LESS							= 0x0201,
			ALPHAFUNC_EQUAL							= 0x0202,
			ALPHAFUNC_LEQUAL						= 0x0203,
			ALPHAFUNC_GREATER						= 0x0204,
			ALPHAFUNC_NOT_EQUAL						= 0x0205,
			ALPHAFUNC_GEQUAL						= 0x0206,
			ALPHAFUNC_ALWAYS						= 0x0207
		};

		// Depth function
		enum EDepthFunc
		{
			DEPTHFUNC_NEVER							= 0x0200,
			DEPTHFUNC_LESS							= 0x0201,
			DEPTHFUNC_EQUAL							= 0x0202,
			DEPTHFUNC_LESS_EQUAL					= 0x0203,
			DEPTHFUNC_GREATER						= 0x0204,
			DEPTHFUNC_NOT_EQUAL						= 0x0205,
			DEPTHFUNC_GREATER_EQUAL					= 0x0206,
			DEPTHFUNC_ALWAYS						= 0x0207
		};

		// Stencil function
		enum EStencilFunc
		{
			STENCILFUNC_NEVER						= 0x0200,
			STENCILFUNC_LESS						= 0x0201,
			STENCILFUNC_EQUAL						= 0x0202,
			STENCILFUNC_LESS_EQUAL					= 0x0203,
			STENCILFUNC_GREATER						= 0x0204,
			STENCILFUNC_NOT_EQUAL					= 0x0205,
			STENCILFUNC_GREATER_EQUAL				= 0x0206,
			STENCILFUNC_ALWAYS						= 0x0207
		};

		// Stencil operation
		enum EStencilOp
		{
			STENCILOP_ZERO							= 0x0,
			STENCILOP_KEEP							= 0x1E00,
			STENCILOP_REPLACE						= 0x1E01,
			STENCILOP_INCREASE						= 0x1E02,
			STENCILOP_DECREASE						= 0x1E03,
			STENCILOP_INCREASE_WRAP					= 0x8507,
			STENCILOP_DECREASE_WRAP					= 0x8508,
			STENCILOP_INVERT						= 0x150A
		};

		// Blend function
		enum EBlendFunc
		{
			BLENDFUNC_ZERO							= 0x0,
			BLENDFUNC_ONE							= 0x1,
			BLENDFUNC_SRC_COLOR						= 0x0300,
			BLENDFUNC_ONE_MINUS_SRC_COLOR			= 0x0301,
			BLENDFUNC_SRC_ALPHA						= 0x0302,
			BLENDFUNC_ONE_MINUS_SRC_ALPHA			= 0x0303,
			BLENDFUNC_DST_ALPHA						= 0x0304,
			BLENDFUNC_ONE_MINUS_DST_ALPHA			= 0x0305,
			BLENDFUNC_DST_COLOR						= 0x0306,
			BLENDFUNC_ONE_MINUS_DST_COLOR			= 0x0307,
			BLENDFUNC_SRC_ALPHA_SATURATE			= 0x0308,
		};

		// Data type
		enum EType
		{
			TYPE_INT8								= 0x1400,
			TYPE_INT16								= 0x1402,
			TYPE_INT32								= 0x1404,
			TYPE_UINT8								= 0x1401,
			TYPE_UINT16								= 0x1403,
			TYPE_UINT32								= 0x1405,
			TYPE_FLOAT								= 0x1406
		};

		class CDisplayContext
		{
		public:
			bool		Create(const char *pName, int Width, int Height, int ColorBits, int DepthBits, int StencilBits, int Flags = 0);
			bool		Destroy();
			void		DumpStates();
			void		SwapBuffers();
			void		Capture(CImage &);

			void		SetShader(int Shader)			{ m_Shader = Shader; }

			bool		IsFullscreen()			const	{ return m_bFullscreen; }
			uint16		GetWidth()				const	{ return m_Width; } 
			uint16		GetHeight()				const	{ return m_Height; }
			uint8		GetColorBufferBits()	const	{ return m_ColorBufferBits; } 
			uint8		GetDepthBufferBits()	const	{ return m_DepthBufferBits; } 
			uint8		GetStencilBufferBits()	const	{ return m_StencilBufferBits; } 
			fp32		GetAspectRatio()		const	{ return fp32(m_Width) / fp32(m_Height); }
			fp32		GetInvAspectRatio()		const	{ return fp32(m_Height) / fp32(m_Width); }
			int			GetShader()				const	{ return m_Shader; }
			EVendor		GetVendor()				const	{ return m_Vendor; }
			ivec2		GetSize()				const	{ return ivec2(m_Width, m_Height); }
			bool		IsAlive()				const	{ return m_bAlive; }

			friend void	OnContextResize(int, int);
			friend int	OnContextDestroy();

			TSignal1<CDisplayContext&> ResizeSignal;

		private:
			bool		m_bAlive;
			bool		m_bFullscreen;
			uint16		m_Width;
			uint16		m_Height;
			uint8		m_ColorBufferBits;
			uint8		m_DepthBufferBits;
			uint8		m_StencilBufferBits;

			int			m_Shader;
			EVendor		m_Vendor;
		};

		bool		CreateContext(const char *pName, int Width, int Height, int ColorBits, int DepthBits, int StencilBits, int Flags = 0);
		CDisplayContext& GetDisplayContext();
		void		OnContextResize(int, int);
		int			OnContextDestroy();

		bool		IsVendor(EVendor);
		bool		CheckExtension(const char *pName);
		void		Clear(int);
		void		Finish();
		void		Flush();

		// Framebuffers
		void		SetFramebuffer(const CFramebuffer &);
		void		SetMainFramebuffer();

		// Shaders
		void		SetShader(CShader &Shader);
		void		SetShader(CShader *pShader);
		void		SetShaderConstant(int Handle, int Value, int Count = 1);
		void		SetShaderConstant(int Handle, fp32 Value, int Count = 1);
		void		SetShaderConstant(int Handle, const vec2 &Value, int Count = 1);
		void		SetShaderConstant(int Handle, const vec3 &Value, int Count = 1);
		void		SetShaderConstant(int Handle, const vec4 &Value, int Count = 1);
		void		SetShaderConstant(int Handle, const ivec2 &Value, int Count = 1);
		void		SetShaderConstant(int Handle, const ivec3 &Value, int Count = 1);
		void		SetShaderConstant(int Handle, const ivec4 &Value, int Count = 1);
		void		SetShaderConstant(int Handle, const mat4 &Value, int Count = 1);
		void		SetShaderConstant(const char *pName, int Value, int Count = 1);
		void		SetShaderConstant(const char *pName, fp32 Value, int Count = 1);
		void		SetShaderConstant(const char *pName, const vec2 &Value, int Count = 1);
		void		SetShaderConstant(const char *pName, const vec3 &Value, int Count = 1);
		void		SetShaderConstant(const char *pName, const vec4 &Value, int Count = 1);
		void		SetShaderConstant(const char *pName, const ivec2 &Value, int Count = 1);
		void		SetShaderConstant(const char *pName, const ivec3 &Value, int Count = 1);
		void		SetShaderConstant(const char *pName, const ivec4 &Value, int Count = 1);
		void		SetShaderConstant(const char *pName, const mat4 &Value, int Count = 1);
		int			GetShaderConstantHandle(const char *pName);

		int			GetVertexAttributeHandle(const char *pName);
		void		EnableVertexAttribArray(int Id);
		void		DisableVertexAttribArray(int Id);
		void		SetVertexAttribArray(int Id, const void *pAttribArray, int Size, int Stride = 0, EType Type = TYPE_FLOAT);

		// Vertex Arrays
		void		DrawVertexArray(EPrimitive Primitive, const void *pVertexArray, int VertexSize, int Count, int Stride = 0, EType Type = TYPE_FLOAT);
		void		DrawIndexedVertexArray(EPrimitive Primitive, const uint16 *pIndexBuffer, uint16 IndexCount, const void *pVertexArray, int VertexSize, int Stride = 0, EType Type = TYPE_FLOAT);

		// Matrices
		void		LoadModelViewMatrix(const mat4 &);
		void		MultModelViewMatrix(const mat4 &);
		void		LoadProjectionMatrix(const mat4 &);

		void		GetModelviewMatrix(fp32 [16]);
		void		GetProjectionMatrix(fp32 [16]);

		void		PushTransform();
		void		PushProjection();
		void		PopTransform();
		void		PopProjection();

		void		ResetModelViewMatrix();
		void		MultPerspectiveProjection(fp32 FOV, fp32 NearClip, fp32 FarClip);
		void		MultPerspectiveProjection(fp32 FOV, fp32 NearClip, fp32 FarClip, fp32 AspectRatio);
		void		MultInfPerspectiveProjection(fp32 FOV, fp32 NearClip);
		void		MultInfPerspectiveProjection(fp32 FOV, fp32 NearClip, fp32 InvAspectRatio);
		void		MultOrthoProjection(fp32 left, fp32 right, fp32 bottom, fp32 top, fp32 near = -1, fp32 far = 1);

		void		QuickLoadPerspectiveProjection(fp32 FOV, fp32 NearClip, fp32 FarClip, fp32 AspectRatio);
		void		QuickLoadPerspectiveProjection(fp32 FOV, fp32 NearClip, fp32 FarClip);
		void		QuickLoadInfPerspectiveProjection(fp32 FOV, fp32 NearClip);
		void		QuickLoadOrthoProjection(fp32 near = -1, fp32 far = 1);
		void		QuickLoadOrthoProjection(fp32 left, fp32 right, fp32 bottom, fp32 top, fp32 near = -1, fp32 far = 1);
		void		QuickLoadPickMatrix(int x, int y, int w, int h);

		// States
		void		SetClearColor(fp32, fp32, fp32, fp32);
		void		SetColorWrite(bool);

		void		SetAlphaTest(bool);
		void		SetAlphaFunc(EAlphaFunc, fp32 Ref);
		void		SetCullFace(ECullFace);
		void		SetDepthTest(bool);
		void		SetDepthWrite(bool);
		void		SetDepthFunc(EDepthFunc);

		void		SetClearStencil(int);
		void		SetStencilTest(bool);
		void		SetStencilMask(int);
		void		SetStencilOp(EStencilOp Fail, EStencilOp ZFail, EStencilOp ZPass);
		void		SetStencilOpBack(EStencilOp Fail, EStencilOp ZFail, EStencilOp ZPass);
		void		SetStencilOpFront(EStencilOp Fail, EStencilOp ZFail, EStencilOp ZPass);
		void		SetStencilFunc(EStencilFunc Func, int Ref, int Mask);
		void		SetStencilFunc(EStencilFunc FrontFunc, EStencilFunc BackFunc, int Ref, int Mask);

		void		EnableBlend(EBlendFunc Src, EBlendFunc Dst);
		void		DisableBlend();

		void		SetTextureUnit(int);

		void		PushStates();
		void		PopStates();

		// Misc
		void		SetPointSize(fp32 Size);
		void		SetLineWidth(fp32 Size);
		void		SetPolygonMode(EPolygonMode Mode);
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

#define CheckError() CheckErrorImpl(__FILE__, __LINE__)

#ifndef CONF_RELEASE
		bool CheckErrorImpl(const char *pFile, int Line);
#else
		inline bool	CheckErrorImpl(const char *pFile, int Line) { return true; }
#endif
	}
}

#endif
