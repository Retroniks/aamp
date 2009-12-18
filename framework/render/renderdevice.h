// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// File: renderdevice.h
//
// Copyright (C) Markus Buretorp
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

#ifndef FRAMEWORK_RENDERDEVICE
#define FRAMEWORK_RENDERDEVICE

#include <framework/base/registry.h> // !!! TEMP !!!
#include <framework/base/base.h>
#include <framework/base/signal.h>
#include <framework/math/vec2.h>
#include <framework/math/vec3.h>
#include <framework/math/vec4.h>
#include <framework/math/mat4.h>

namespace NFramework
{
	class CImage;
	class CTexture;
	class CIndexBuffer;
	class CVertexBuffer;
	class CUniformBuffer;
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
		RD_CLEARFLAG_COLOR					= F_BIT(0),
		RD_CLEARFLAG_DEPTH					= F_BIT(1),
		RD_CLEARFLAG_STENCIL				= F_BIT(2),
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
		RD_FMT_R8,											// Integer format
		RD_FMT_RGB8,										// Integer format
		RD_FMT_RGBA8,										// Integer format
		RD_FMT_RGB10_A2,									// Integer format
		RD_FMT_R16F,										// Float format
		RD_FMT_R32F,										// Float format
		RD_FMT_RGBA16F,										// Float format
		RD_FMT_RGBA32F,										// Float format
	};

	// Depth formats
	enum ERenderDeviceFmtDepth
	{
		RD_ZFMT_Z16,										// 16-bit
		RD_ZFMT_Z24,										// 24-bit
		RD_ZFMT_Z32,										// 32-bit
		RD_ZFMT_Z24_S8,										// Interleaved depth (24-bit) and stencil (8-bit)
	};

	// Texture types
	enum ERenderDeviceTexture
	{
		RD_TEXTURE_2D,
		RD_TEXTURE_3D,
		RD_TEXTURE_CUBEMAP,
	};

	// Texture clamp
	enum ERenderDeviceTexClamp
	{
		RD_CLAMP_NONE,										// No clamping so texture will repeat
		RD_CLAMP_EDGE,										// Clamp texcoords to edges
	};

	// Texture filters
	enum ERenderDeviceTexFilter
	{
		RD_FILTER_NEAREST,									// Simple point sampling
		RD_FILTER_BILINEAR,									// Bilinear sampling (four samples interpolated)
		RD_FILTER_TRILINEAR,								// Bilinear with linear mipmap interpolation
	};

	// Texture compression
	enum ERenderDeviceTexCompress
	{
		RD_COMPRESS_NONE,									// Uncompressed texture
		RD_COMPRESS_DXT1,									// DXT1 compression
		RD_COMPRESS_DXT5,									// DXT5 compression
		RD_COMPRESS_S3TC,									// S3TC compression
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
		RD_STENCILTEST_LESS_EQUAL,
		RD_STENCILTEST_EQUAL,
		RD_STENCILTEST_NOT_EQUAL,
		RD_STENCILTEST_GREATER,
		RD_STENCILTEST_GREATER_EQUAL,
		RD_STENCILTEST_ALWAYS,
	};

	// Stencil operations
	enum ERenderDeviceStencilOp
	{
		RD_STENCILOP_ZERO,
		RD_STENCILOP_KEEP,
		RD_STENCILOP_REPLACE,
		RD_STENCILOP_INCR,
		RD_STENCILOP_DECR,
		RD_STENCILOP_INCR_WRAP,
		RD_STENCILOP_DECR_WRAP,
		RD_STENCILOP_INVERT,
	};

	// Blend functions
	enum ERenderDeviceBlendMode
	{
		RD_BLENDMODE_REPLACE,								// sc
		RD_BLENDMODE_ADD,									// sc + dc
		RD_BLENDMODE_SCREEN,								// sc + dc*(1-sc)
		RD_BLENDMODE_MODULATE,								// sc * dc
		RD_BLENDMODE_ALPHAADD,								// sc*sa + dc)
		RD_BLENDMODE_ALPHABLEND,							// sc*sa + dc*(1-sa)
		RD_BLENDMODE_ALPHABLEND_PREMULT,					// sc + dc*(1-sa)
	};

	// Data types
	enum ERenderDeviceDataType
	{
		RD_DATATYPE_INT8,
		RD_DATATYPE_INT16,
		RD_DATATYPE_INT32,
		RD_DATATYPE_UINT8,
		RD_DATATYPE_UINT16,
		RD_DATATYPE_UINT32,
		RD_DATATYPE_FLOAT32,
	};

	// Buffer map mode
	enum ERenderDeviceMap
	{
		RD_MAP_READ,										// Read only
		RD_MAP_WRITE,										// Write only
		RD_MAP_READWRITE,									// Read and write
	};

	// Buffer usage
	enum ERenderDeviceUsage
	{
		RD_USAGE_STATIC,									// Static usage. Fill once render many
		RD_USAGE_DYNAMIC									// Dynamic usage. Fill many render many
	};

	// Vertex attributes
	enum ERenderDeviceVertexAttrib
	{
		RD_VERTEXATTRIB_POSITION,							// "VPosition"
		RD_VERTEXATTRIB_NORMAL,								// "VNormal"
		RD_VERTEXATTRIB_TANGENT,							// "VTangent"
		RD_VERTEXATTRIB_TEXCOORD0,							// "VTexCoord0"
		RD_VERTEXATTRIB_TEXCOORD1,							// "VTexCoord1"
		RD_VERTEXATTRIB_COLOR,								// "VColor"
		RD_MAX_VERTEXATTRIB,
	};

	// Misc constants
	enum
	{
		RD_MAX_TEXTURES						= 8,			// Maximum number of textures in a render attrib
		RD_MAX_UNIFORMBUFFERS						= 1,			// Maximum number of textures in a render attrib
		RD_MAX_SHADERUNIFORM				= 8,			// Maximum number of shader uniforms in a render attrib
	};

	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	// Class:		CRenderAttrib
	// Description: Render attribute state. Need shrinkage
	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	class CRenderAttrib
	{
		friend class CTexture;
		friend class CRenderTarget;
		friend class CRenderDevice;

	public:
		CRenderAttrib();
		~CRenderAttrib();

		// Set shader from hash
		void SetShader(int32 Hash, int32 Variation = 0);
		// Set shader from name (REMOVE)
		void SetShader(const char *pName, int32 Variation = 0);
		// Set texture
		void SetTexture(int iSlot, CTexture *);
		// Sets depth-test mode
		void SetZTest(ERenderDeviceZTest ZTest)						{ m_ZTest = ZTest; }
		// Sets face culling mode
		void SetCullMode(ERenderDeviceCullMode CullMode)			{ m_CullMode = CullMode; }
		// Sets blend mode
		void SetBlendMode(ERenderDeviceBlendMode BlendMode)			{ m_BlendMode = BlendMode;}
		// Sets raster mode
		void SetRasterMode(ERenderDeviceRasterMode RasterMode)		{ m_RasterMode = RasterMode;}
		// Sets depth offset values (0 - 15)
		void SetDepthOffset(int Factor, int Units)					{ m_DepthOffset = (Factor<<4) | Units; }
		// Enables or disables writes to the depth buffer
		void SetZWrite(bool bWriteZ)								{ m_bWriteZ = bWriteZ; }
		// Enables or disables writes to the color buffer
		void SetColorWrite(bool bWriteColor)						{ m_bWriteColor = bWriteColor; }
		// Enables or disables the stencil buffer
		void SetStencil(bool bStencil)								{ m_bStencil = bStencil; }
		// Sets stencil mask to	enable and disable writing of individual bits
		void SetStencilMask(uint8 Mask)								{ m_StencilMask = Mask; }
		// Sets stencil test mode for both back and front faces
		void SetStencilTest(ERenderDeviceStencilTest Test, int Ref, int Mask);
		// Sets stencil test mode for back faces
		void SetStencilTestBack(ERenderDeviceStencilTest Test, int Ref, int Mask);
		// Sets stencil test mode for front faces
		void SetStencilTestFront(ERenderDeviceStencilTest Test, int Ref, int Mask);
		// Sets stencil operation for both back and front faces
		void SetStencilOp(ERenderDeviceStencilOp StencilFail, ERenderDeviceStencilOp ZFail, ERenderDeviceStencilOp ZPass);
		// Sets stencil operator for back faces
		void SetStencilOpBack(ERenderDeviceStencilOp StencilFail, ERenderDeviceStencilOp ZFail, ERenderDeviceStencilOp ZPass);
		// Sets stencil operator for front faces
		void SetStencilOpFront(ERenderDeviceStencilOp StencilFail, ERenderDeviceStencilOp ZFail, ERenderDeviceStencilOp ZPass);
		// Set scissor box
		void SetScissor(const ivec2 &Min, const ivec2 &Max);
		// Disables scissor box
		void SetScissorDisabled();

		// Set vertex attribute stride
		void SetVertexStride(int Stride);
		// Set vertex attribute
		void SetVertexAttrib(ERenderDeviceVertexAttrib iAttrib, int ByteOffset, int nComp, ERenderDeviceDataType = RD_DATATYPE_FLOAT32);
		// Set shader attribute
		void SetShaderUniform(int iUniform, fp32 Value)				{ m_ShaderUniforms[iUniform].SetValue(Value); }
		// Set shader attribute
		void SetShaderUniform(int iUniform, int32 Value)			{ m_ShaderUniforms[iUniform].SetValue(Value); }
		// Set shader attribute
		void SetShaderUniform(int iUniform, const vec2 &Value)		{ m_ShaderUniforms[iUniform].SetValue(Value); }
		// Set shader attribute
		void SetShaderUniform(int iUniform, const vec3 &Value)		{ m_ShaderUniforms[iUniform].SetValue(Value); }
		// Set shader attribute
		void SetShaderUniform(int iUniform, const vec4 &Value) 		{ m_ShaderUniforms[iUniform].SetValue(Value); }
		// Set shader attribute
		void SetShaderUniform(int iUniform, const ivec2 &Value) 	{ m_ShaderUniforms[iUniform].SetValue(Value); }
		// Set shader attribute
		void SetShaderUniform(int iUniform, const ivec3 &Value) 	{ m_ShaderUniforms[iUniform].SetValue(Value); }
		// Set shader attribute
		void SetShaderUniform(int iUniform, const ivec4 &Value) 	{ m_ShaderUniforms[iUniform].SetValue(Value); }
		// Set shader attribute
		void SetShaderUniform(int iUniform, const mat4 &Value)		{ m_ShaderUniforms[iUniform].SetValue(Value); }
		//
		void SetUniformBuffer(int iIndex, CUniformBuffer *);

		// Clear all texture slots
		void ClearTextures();
		// Clear all vertex attributes
		void ClearVertexAttribs();
		// Clear all shader attributes
		void ClearShaderUniforms();

	private:
		CUniformBuffer* m_Uniforms[RD_MAX_UNIFORMBUFFERS];
		CTexture*		m_Textures[RD_MAX_TEXTURES];
		CVariant		m_ShaderUniforms[RD_MAX_SHADERUNIFORM];
		uint32			m_VertexAttribs[RD_MAX_VERTEXATTRIB];
		int32			m_Shader				: 32;
		int32			m_ShaderVariation		: 32;
		uint16			m_VertexStride			: 12;
		uint64			m_Scissor				: 48;
		uint32 			m_StencilTestBack		: 20;			// Test  | (Ref<<4) | (Mask<<12)
		uint32 			m_StencilTestFront		: 20;			// Test  | (Ref<<4) | (Mask<<12)
		uint16 			m_StencilOpBack			: 16;			// SFail | (ZFail<<4) | (ZPass<<8)
		uint16 			m_StencilOpFront		: 16;			// SFail | (ZFail<<4) | (ZPass<<8)
		uint8			m_StencilMask			: 8;
		uint8			m_DepthOffset			: 8;
		uint8 			m_BlendMode				: 4;
		uint8 			m_ZTest					: 3;
		uint8 			m_CullMode				: 2;
		uint8 			m_RasterMode			: 2;
		uint8 			m_bWriteZ				: 1;
		uint8 			m_bWriteColor			: 1;
		uint8 			m_bStencil				: 1;

#ifdef D_CONF_DEBUG
		const char *m_pShaderName;
#endif
	};

	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	// Class:		CRenderDeviceStat
	// Description: Render device stats
	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	class CRenderDeviceStat
	{
	public:
		void Reset()
		{
			m_nRenderCalls = 0;
			m_nTriangles = 0;
		}

		int32 m_nRenderCalls;
		int32 m_nTriangles;
	};

	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	// Class:		CRenderDevice
	// Description: Render device abstraction layer
	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	class CRenderDevice
	{
		friend class CTexture;
		friend class CRenderTarget;

	public:
		CRenderDevice();
		~CRenderDevice();

		// Creates the render device
		bool Create(int Flags, int Width, int Height, const char *pName);
		// Destroys the render device
		void Destroy();
		// Wait for device operations to be completed (for debugging purposes only)
		void Wait();
		// Page flip double buffers
		void PageFlip();

		// Loads all shaders from the specified path
		void LoadShaders(const char *pPath);
		// Reloads all loaded shaders
		void ReloadShaders();

		// Sets the color clear value
		void SetColorClear(const vec4 &ClearColor);
		// Sets the stencil clear value
		void SetStencilClear(int Value);
		// Clear buffers
		void Clear(int ClearFlags);

		// Render a vertex buffer
		void Render(const CVertexBuffer *, const CRenderAttrib &, ERenderDevicePrim, int iFirst, int nCount);
		// Render a vertex buffer using a index buffer
		void Render(const CVertexBuffer *, const CIndexBuffer *, const CRenderAttrib &, int iFirst, int nCount);

		// Set viewport size
		void SetViewport(const ivec2 &Pos, const ivec2 &Size);
		// Set active render target
		void SetRenderTarget(const CRenderTarget &);
		// Set backbuffer as active render target
		void SetMainRenderTarget();

		// Returns the dimensions of the main rendertarget
		ivec2 GetMainRenderTargetSize() const { return ivec2(m_Width, m_Height); }
		// Returns the number of draw calls since the last page flip
		const CRenderDeviceStat& GetStat() const { return m_Stat; }
		// Returns true if the device is alive
		bool IsAlive() const { return m_bAlive; }
		// Returns the vendor enum
		ERenderDeviceVendor GetVendor() const { return ERenderDeviceVendor(m_Vendor); };
		// Returns the primary render device
		static CRenderDevice* GetPrimary();

		// Called when the rendering context is resized
		void OnContextResize(const ivec2 &Size);
		// Called when the rendering context is destroyed
		void OnContextDestroy();

		// Resize signal
		TSignal1<CRenderDevice*> Signal_OnResize;

		// Internal functions only
		static int TranslateUsage(ERenderDeviceUsage);
		static int TranslateDataType(ERenderDeviceDataType);
		static int TranslateClearFlags(int);
		static int TranslateStencilOp(ERenderDeviceStencilOp);
		static int TranslateStencilTest(ERenderDeviceStencilTest);
		static int TranslateAccessMode(ERenderDeviceMap);
		static int TranslateFmtColor(ERenderDeviceFmtColor);
		static int TranslateFmtDepth(ERenderDeviceFmtDepth);
		static int TranslateTexClamp(ERenderDeviceTexClamp);
		static int TranslateTexFilter(ERenderDeviceTexFilter);
		static int TranslateTexture(ERenderDeviceTexture);
		static int TranslatePrimitive(ERenderDevicePrim);

	private:
		void ReplicateAttrib(const CRenderAttrib &, int VertexAttribOffset, bool bForce = false);

	private:
		int16 m_Width;
		int16 m_Height;
		int16 m_Vendor;
		int16 m_bAlive;

		CRenderAttrib m_Attrib;
		CRenderDeviceStat m_Stat;

		struct SRD_ImplData* m_pImplData;
		static CRenderDevice* ms_pPrimaryDeivce;
	};

	// ----------------------------------------------------------------
	// Debugging
#ifdef D_CONF_RELEASE
	#define RD_CHECKERRORS()
#else
	void RD_CheckErrors(const char *pFile, int Line);
	#define RD_CHECKERRORS() RD_CheckErrors(__FILE__, __LINE__)
#endif
}

#endif
