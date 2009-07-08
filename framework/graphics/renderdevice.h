// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// File: renderdevice.h
//
// Copyright (C) Markus Buretorp
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

#ifndef FRAMEWORK_RENDERDEVICE
#define FRAMEWORK_RENDERDEVICE

#include <framework/base/base.h>
#include <framework/base/signal.h>
#include <framework/math/vec2.h>
#include <framework/math/vec3.h>
#include <framework/math/vec4.h>
#include <framework/math/mat4.h>

namespace NFramework
{
	class CImage;
	class CShader;
	class CTexture;
	class CVertexBuffer;
	class CRenderTarget;

	// Flags
	enum ERenderDeviceFlag
	{
		RD_FLAG_FULLSCREEN					= F_BIT(0),
	};

	// Render capabilities
	enum ERenderDeviceCaps
	{
		RD_CAPS_SHADERMODEL_2_0				= F_BIT(0),
		RD_CAPS_SHADERMODEL_3_0				= F_BIT(1),
		RD_CAPS_SHADERMODEL_4_0				= F_BIT(2),
	};

	// Device vendor
	enum ERenderDeviceVendor
	{
		RD_VENDOR_ATI,
		RD_VENDOR_INTEL,
		RD_VENDOR_NVIDIA,
		RD_VENDOR_OTHER,
	};

	// Clear flags
	enum ERenderDeviceClearFlag
	{
		RD_CLEARFLAG_COLOR,
		RD_CLEARFLAG_DEPTH,
		RD_CLEARFLAG_STENCIL,
	};

	// Cull mode
	enum ERenderDeviceCullMode
	{
		RD_CULLMODE_NEVER,
		RD_CULLMODE_BACKFACE,
		RD_CULLMODE_FRONTFACE,
	};

	// Color formats
	enum ERenderDeviceFmtColor
	{
		RD_FMT_UNDEFINED					= 0,
		RD_FMT_LUMINANCE8					= 0x8040,	// Integer format
		RD_FMT_RGBA8						= 0x8058,	// Integer format
		RD_FMT_RGB10_A2						= 0x8059,	// Integer format
		RD_FMT_LUMINANCE16F					= 0x881E,	// Float format
		RD_FMT_LUMINANCE32F					= 0x8818,	// Float format
		RD_FMT_RGBA16F						= 0x881A,	// Float format
		RD_FMT_RGBA32F						= 0x8814,	// Float format
	};

	// Depth formats
	enum ERenderDeviceFmtDepth
	{
		RD_ZFMT_UNDEFINED					= 0,		// Undefined
		RD_ZFMT_Z16							= 0x81A5,	// 16-bit
		RD_ZFMT_Z24							= 0x81A6,	// 24-bit
		RD_ZFMT_Z32							= 0x81A7,	// 32-bit
		RD_ZFMT_Z24_S8						= 0x88F0,	// Interleaved depth (24-bit) and stencil (8-bit)
	};

	// Texture filters
	enum ERenderDeviceTexFilter
	{
		RD_TEXFILTER_NEAREST,
		RD_TEXFILTER_NEAREST_MIPMAP,
		RD_TEXFILTER_LINEAR,
		RD_TEXFILTER_LINEAR_MIPMAP,
	};

	// Primitives
	enum ERenderDevicePrim
	{
		RD_PRIM_LINE,
		RD_PRIM_TRIANGLE,
		RD_PRIM_TRIANGLE_STRIP,
	};

	// Raster modes
	enum ERenderDeviceRasterMode
	{
		RD_RASTERMODE_WIRE,
		RD_RASTERMODE_FILL,
	};

	// Z-test
	enum ERenderDeviceZTest
	{
		RD_ZTEST_LESS,
		RD_ZTEST_LESS_EQUAL,
		RD_ZTEST_EQUAL,
		RD_ZTEST_NOT_EQUAL,
		RD_ZTEST_GREATER,
		RD_ZTEST_GREATER_EQUAL,
		RD_ZTEST_ALWAYS,
	};

	// Stencil functions
	enum ERenderDeviceStencilTest
	{
		RD_STENCILTEST_LESS,
		RD_STENCILTEST_EQUAL,
		RD_STENCILTEST_LESS_EQUAL,
		RD_STENCILTEST_GREATER,
		RD_STENCILTEST_NOT_EQUAL,
		RD_STENCILTEST_GREATER_EQUAL,
		RD_STENCILTEST_ALWAYS,
	};

	// Stencil operations
	enum ERenderDeviceStencilOp
	{
		RD_STENCILOP_ZERO,
		RD_STENCILOP_KEEP,
		RD_STENCILOP_REPLACE,
		RD_STENCILOP_INCREASE,
		RD_STENCILOP_DECREASE,
		RD_STENCILOP_INCREASE_WRAP,
		RD_STENCILOP_DECREASE_WRAP,
		RD_STENCILOP_INVERT,
	};

	// Blend functions
	enum ERenderDeviceBlendMode
	{
		RD_BLENDMODE_REPLACE,							// Replaces dc with sc				[sc]
		RD_BLENDMODE_ADD,								// Additive blending				[sc + dc]
		RD_BLENDMODE_MODULATE,							// Modulate blending				[sc * dc]
		RD_BLENDMODE_ALPHAADD,							// Alpha additive blending			[sc*sa + dc)]
		RD_BLENDMODE_ALPHABLEND,						// Alpha blending					[sc*sa + dc*(1-sa)]
		RD_BLENDMODE_ALPHABLEND_PREMULT,				// Pre-multiplied alpha blending	[sc + dc*(1-sa)]
	};													// ...where sc = Source Color, dc = Dest Color, sa = Source Alpha

	// Data types
	enum ERenderDeviceDataType
	{
		RD_TYPE_INT8						= 0x1400,
		RD_TYPE_INT16						= 0x1402,
		RD_TYPE_INT32						= 0x1404,
		RD_TYPE_UINT8						= 0x1401,
		RD_TYPE_UINT16						= 0x1403,
		RD_TYPE_UINT32						= 0x1405,
		RD_TYPE_FLOAT						= 0x1406,
	};

	// Vertex buffer access mode
	enum ERenderDeviceAccessMode
	{
		RD_ACCESSMODE_READ,
		RD_ACCESSMODE_WRITE,
		RD_ACCESSMODE_READ_WRITE,
	};

	// Vertex buffer type
	enum ERenderDeviceBufferType
	{
		RD_VBTYPE_STATIC,
		RD_VBTYPE_DYNAMIC
	};

	// Misc
	enum
	{
		RD_INVALID_TEXTURE					= 0,
		RD_INVALID_VERTEXBUFFER				= 0,
	};

	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	// Class:		CRenderAttrib
	// Description: Render attribute state
	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	class CRenderAttrib
	{
		friend class CRenderDevice;

	public:
		CRenderAttrib();
		~CRenderAttrib();

		// Sets depth-test mode
		void SetZTest(ERenderDeviceZTest ZTest)						{ m_ZTest = ZTest; }
		// Sets face culling mode
		void SetCullFace(ERenderDeviceCullMode CullMode)			{ m_CullMode = CullMode; }
		// Sets blend mode
		void SetBlendMode(ERenderDeviceBlendMode BlendMode)			{ m_BlendMode = BlendMode;}
		// Sets raster mode
		void SetRasterMode(ERenderDeviceRasterMode RasterMode)		{ m_RasterMode = RasterMode;}
		// Enables or disables writes to the depth buffer
		void SetWriteZ(bool bWriteZ)								{ m_bWriteZ = bWriteZ; }
		// Enables or disables writes to the color buffer
		void SetWriteColor(bool bWriteColor)						{ m_bWriteColor = bWriteColor; }
		// Enables or disables the stencil buffer
		void SetStencil(bool bStencil)								{ m_bStencil = bStencil; }
		// Sets stencil test mode for both back and front faces
		void SetStencilTest(ERenderDeviceStencilTest Test, int Ref, int Mask);
		// Sets stencil test mode for both back and front faces
		void SetStencilTest(ERenderDeviceStencilTest FrontTest, ERenderDeviceStencilTest BackTest, int Ref, int Mask);
		// Sets stencil operation for both back and front faces
		void SetStencilOp(ERenderDeviceStencilOp StencilFail, ERenderDeviceStencilOp ZFail, ERenderDeviceStencilOp ZPass);
		// Sets stencil operator for back faces
		void SetStencilOpBack(ERenderDeviceStencilOp StencilFail, ERenderDeviceStencilOp ZFail, ERenderDeviceStencilOp ZPass);
		// Sets stencil operator for front faces
		void SetStencilOpFront(ERenderDeviceStencilOp StencilFail, ERenderDeviceStencilOp ZFail, ERenderDeviceStencilOp ZPass);
		// Set shader
		void SetShader(const CShader *);

	private:
		int8 m_ZTest;
		int8 m_CullMode;
		int8 m_BlendMode;
		int8 m_RasterMode;
		int8 m_bWriteZ;
		int8 m_bWriteColor;
		int8 m_bStencil;
		int32 m_StencilTest;		// Front | Back  | Ref   | Mask		(8-bits each)
		int32 m_StencilOpBack;		// SFail | ZFail | ZPass | UNUSED	(8-bits each)
		int32 m_StencilOpFront;		// SFail | ZFail | ZPass | UNUSED	(8-bits each)
		int32 m_hShader;
	};

	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	// Class:		CRenderDevice
	// Description: Render device abstraction layer
	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	class CRenderDevice
	{
	public:
		CRenderDevice();
		~CRenderDevice();

		// Initializes the render device
		bool Initialize(int Caps, int Flags, int Width, int Height, const char *pName);
		// Wait for device operations to be completed (for debugging purposes only)
		void WaitDevice();

		void RenderVertexBuffer(CVertexBuffer *, CRenderAttrib *, const mat4 &MVP);

		// Set active render target
		void SetRenderTarget(const CRenderTarget &);
		// Set backbuffer as active render target
		void SetMainRenderTarget();

		// Returns the primary render device
		static CRenderDevice* GetPrimary();

	private:
		void ReflectAttrib(CRenderAttrib *);
		void ReflectZTest(int8);
		void ReflectCullMode(int8);
		void ReflectBlendMode(int8);
		void ReflectRasterMode(int8);

		void CheckErrors(const char *pFile, int Line);

	private:
		CRenderAttrib m_Attrib;
		int8 m_Vendor;

		static CRenderDevice ms_PrimaryDeivce;
	};

	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	// Class:		CVertexBuffer
	// Description: N/A
	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	class CVertexBuffer
	{
	public:
	private:
	};

	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	// Class:		CVertexBufferAllocator
	// Description: Utility class
	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	class CVertexBufferAllocator
	{
		enum
		{
			ALIGN = 4
		};

	public:
		template <typename T> int Alloc(int n)
		{
			int Size = sizeof(T)*n + (ALIGN-1);
			int Offset = m_nAllocBytes;

			m_nAllocBytes += Size;

			return (Offset + (ALIGN-1)) & ~(ALIGN-1);
		}
	
		TSharedPtr<CVertexBuffer> CommitAlloc();

	private:
		int32 m_nBytes;
	};

	//////////////////////////////////////////////////////////////////////////
	//////////////////////////////////////////////////////////////////////////
	//////////////////////////////////////////////////////////////////////////

	namespace NGraphicsKit
	{
		// Flags
		enum EFlag
		{
			FLAG_FULLSCREEN						= 1,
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
			CLEAR_COLOR							= 0x4000,
			CLEAR_DEPTH							= 0x0100,
			CLEAR_STENCIL						= 0x0400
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
			FORMAT_DEPTH_UNDEFINED				= 0,
			FORMAT_DEPTH16						= 0x81A5,						// GL_DEPTH_COMPONENT16
			FORMAT_DEPTH24						= 0x81A6,						// GL_DEPTH_COMPONENT24
			FORMAT_DEPTH32						= 0x81A7,						// GL_DEPTH_COMPONENT32
			FORMAT_DEPTH24_STENCIL8				= 0x88F0						// GL_DEPTH24_STENCIL8_EXT
		};

		// Texture filters
		enum ETextureFilter
		{
			FILTER_NEAREST						= 0x2600,
			FILTER_NEAREST_MIPMAP				= 0x2700,
			FILTER_LINEAR						= 0x2601,
			FILTER_LINEAR_MIPMAP				= 0x2703
		};

		// Primitives
		enum EPrimitive
		{
			PRIMITIVE_LINES						= 0x0001,
			PRIMITIVE_LINELOOP					= 0x0002,
			PRIMITIVE_LINESTRIP					= 0x0003,
			PRIMITIVE_TRIANGLES					= 0x0004,
			PRIMITIVE_TRIANGLESTRIP				= 0x0005,
			PRIMITIVE_QUADS						= 0x0007,
			PRIMITIVE_QUADSTRIP					= 0x0008
		};

		// Polygon modes
		enum EPolygonMode
		{
			POLYGONMODE_LINE					= 0x1B01,
			POLYGONMODE_FILL					= 0x1B02
		};

		// Alpha functions
		enum EAlphaFunc
		{
			ALPHAFUNC_NEVER						= 0x0200,
			ALPHAFUNC_LESS						= 0x0201,
			ALPHAFUNC_EQUAL						= 0x0202,
			ALPHAFUNC_LEQUAL					= 0x0203,
			ALPHAFUNC_GREATER					= 0x0204,
			ALPHAFUNC_NOT_EQUAL					= 0x0205,
			ALPHAFUNC_GEQUAL					= 0x0206,
			ALPHAFUNC_ALWAYS					= 0x0207
		};

		// Depth functions
		enum EDepthFunc
		{
			DEPTHFUNC_NEVER						= 0x0200,
			DEPTHFUNC_LESS						= 0x0201,
			DEPTHFUNC_EQUAL						= 0x0202,
			DEPTHFUNC_LESS_EQUAL				= 0x0203,
			DEPTHFUNC_GREATER					= 0x0204,
			DEPTHFUNC_NOT_EQUAL					= 0x0205,
			DEPTHFUNC_GREATER_EQUAL				= 0x0206,
			DEPTHFUNC_ALWAYS					= 0x0207
		};

		// Stencil functions
		enum EStencilFunc
		{
			STENCILFUNC_NEVER					= 0x0200,
			STENCILFUNC_LESS					= 0x0201,
			STENCILFUNC_EQUAL					= 0x0202,
			STENCILFUNC_LESS_EQUAL				= 0x0203,
			STENCILFUNC_GREATER					= 0x0204,
			STENCILFUNC_NOT_EQUAL				= 0x0205,
			STENCILFUNC_GREATER_EQUAL			= 0x0206,
			STENCILFUNC_ALWAYS					= 0x0207
		};

		// Stencil operations
		enum EStencilOp
		{
			STENCILOP_ZERO						= 0x0,
			STENCILOP_KEEP						= 0x1E00,
			STENCILOP_REPLACE					= 0x1E01,
			STENCILOP_INCREASE					= 0x1E02,
			STENCILOP_DECREASE					= 0x1E03,
			STENCILOP_INCREASE_WRAP				= 0x8507,
			STENCILOP_DECREASE_WRAP				= 0x8508,
			STENCILOP_INVERT					= 0x150A
		};

		// Blend functions
		enum EBlendFunc
		{
			BLENDFUNC_ZERO						= 0x0,
			BLENDFUNC_ONE						= 0x1,
			BLENDFUNC_SRC_COLOR					= 0x0300,
			BLENDFUNC_ONE_MINUS_SRC_COLOR		= 0x0301,
			BLENDFUNC_SRC_ALPHA					= 0x0302,
			BLENDFUNC_ONE_MINUS_SRC_ALPHA		= 0x0303,
			BLENDFUNC_DST_ALPHA					= 0x0304,
			BLENDFUNC_ONE_MINUS_DST_ALPHA		= 0x0305,
			BLENDFUNC_DST_COLOR					= 0x0306,
			BLENDFUNC_ONE_MINUS_DST_COLOR		= 0x0307,
			BLENDFUNC_SRC_ALPHA_SATURATE		= 0x0308,
		};

		// Data types
		enum EDataType
		{
			DATATYPE_INT8						= 0x1400,
			DATATYPE_INT16						= 0x1402,
			DATATYPE_INT32						= 0x1404,
			DATATYPE_UINT8						= 0x1401,
			DATATYPE_UINT16						= 0x1403,
			DATATYPE_UINT32						= 0x1405,
			DATATYPE_FLOAT						= 0x1406
		};

		// Vertex buffer access mode
		enum EVertexBufferAccess
		{
			VBACCESS_READ						= 0x88B8,
			VBACCESS_WRITE						= 0x88B9,
			VBACCESS_READ_WRITE					= 0x88BA
		};

		// Vertex buffer type
		enum EVertexBufferType
		{
			VBTYPE_STATIC						= 0x88E4,
			VBTYPE_DYNAMIC						= 0x88E8
		};

		// Misc
		enum
		{
			INVALID_TEXTURE						= 0,
			INVALID_VERTEXBUFFER				= 0
		};

		// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
		// Class:		CDisplayContext
		// Description: N/A
		// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
		class CDisplayContext
		{
		public:
			bool		Create(const char *pName, int Width, int Height, int ColorBits, int DepthBits, int StencilBits, int Flags = 0);
			bool		Destroy();
			void		DumpStates();
			void		SwapBuffers();
			void		Capture(CImage &);

			void		SetShader(int Shader)			{ m_hShader = Shader; }

			bool		IsFullscreen()			const	{ return m_bFullscreen; }
			uint16		GetWidth()				const	{ return m_Width; } 
			uint16		GetHeight()				const	{ return m_Height; }
			uint8		GetColorBufferBits()	const	{ return m_ColorBufferBits; } 
			uint8		GetDepthBufferBits()	const	{ return m_DepthBufferBits; } 
			uint8		GetStencilBufferBits()	const	{ return m_StencilBufferBits; } 
			fp32		GetAspectRatio()		const	{ return fp32(m_Width) / fp32(m_Height); }
			fp32		GetInvAspectRatio()		const	{ return fp32(m_Height) / fp32(m_Width); }
			int			GetBoundShader()		const	{ return m_hShader; }
			EVendor		GetVendor()				const	{ return m_Vendor; }
			ivec2		GetSize()				const	{ return ivec2(m_Width, m_Height); }
			bool		IsAlive()				const	{ return m_bAlive; }

			friend void	OnContextResize(int, int);
			friend int	OnContextDestroy();

			TSignal1<CDisplayContext&> Signal_OnResize;

		private:
			bool		m_bAlive;
			bool		m_bFullscreen;
			uint16		m_Width;
			uint16		m_Height;
			uint8		m_ColorBufferBits;
			uint8		m_DepthBufferBits;
			uint8		m_StencilBufferBits;

			int			m_hShader;
			EVendor		m_Vendor;
		};

		bool		CreateContext(const char *pName, int Width, int Height, int ColorBits, int DepthBits, int StencilBits, int Flags = 0);
		void		OnContextResize(int, int);
		int			OnContextDestroy();
		CDisplayContext& GetDisplayContext();

		bool		IsVendor(EVendor);
		bool		CheckExtension(const char *pName);
		void		Clear(int);
		void		WaitForGPU();

		// RenderTargets
		void		SetRenderTarget(const CRenderTarget &);
		void		SetMainRenderTarget();

		// Shaders
		void		SetShader(CShader &Shader);
		void		SetShader(CShader *pShader);
		void		SetShaderConstant(int hHandle, int Value, int Count = 1);
		void		SetShaderConstant(int hHandle, fp32 Value, int Count = 1);
		void		SetShaderConstant(int hHandle, const vec2 &Value, int Count = 1);
		void		SetShaderConstant(int hHandle, const vec3 &Value, int Count = 1);
		void		SetShaderConstant(int hHandle, const vec4 &Value, int Count = 1);
		void		SetShaderConstant(int hHandle, const ivec2 &Value, int Count = 1);
		void		SetShaderConstant(int hHandle, const ivec3 &Value, int Count = 1);
		void		SetShaderConstant(int hHandle, const ivec4 &Value, int Count = 1);
		void		SetShaderConstant(int hHandle, const mat4 &Value, int Count = 1);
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
		void		EnableVertexAttribArray(int hHandle);
		void		DisableVertexAttribArray(int hHandle);
		void		SetVertexAttribArray(int hHandle, const void *pAttribArray, int Size, int Stride = 0, EDataType Type = DATATYPE_FLOAT);

		// Vertex Buffers
		int			VertexBuffer_Create(EVertexBufferType, int nBytes);
		void		VertexBuffer_Update(EVertexBufferType, int nBytes, void *pData);
		void*		VertexBuffer_Lock(EVertexBufferAccess);
		void		VertexBuffer_Unlock();
		void		VertexBuffer_Bind(int hVB);
		void		VertexBuffer_Destroy(int hVB);

		// Vertex Arrays
		void		DrawVertexArray(EPrimitive Primitive, const void *pVertexArray, int VertexSize, int Count, int Stride = 0, EDataType Type = DATATYPE_FLOAT);
		void		DrawIndexedVertexArray(EPrimitive Primitive, const uint16 *pIndexBuffer, uint16 IndexCount, const void *pVertexArray, int VertexSize, int Stride = 0, EDataType Type = DATATYPE_FLOAT);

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

		void		LoadPerspectiveProjection(fp32 FOV, fp32 NearClip, fp32 FarClip, fp32 AspectRatio);
		void		LoadPerspectiveProjection(fp32 FOV, fp32 NearClip, fp32 FarClip);
		void		LoadInfPerspectiveProjection(fp32 FOV, fp32 NearClip);
		void		LoadOrthoProjection(fp32 near = -1, fp32 far = 1);
		void		LoadOrthoProjection(fp32 left, fp32 right, fp32 bottom, fp32 top, fp32 near = -1, fp32 far = 1);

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

		void		PushStates();
		void		PopStates();

		// Misc
		void		SetPolygonMode(EPolygonMode Mode);
		void		SetViewport(int x, int y, int w, int h);
		void		RestoreViewport();

		void		EnablePolygonOffset(float Factor, float Unit);
		void		DisablePolygonOffset();

		void		EnableScissorTest(int x0, int y0, int x1, int y1);
		void		DisableScissorTest();

#define CheckError() CheckErrorImpl(__FILE__, __LINE__)

#ifndef D_CONF_RELEASE
		bool CheckErrorImpl(const char *pFile, int Line);
#else
		inline bool	CheckErrorImpl(const char *pFile, int Line) { return true; }
#endif
	}
}

#endif
