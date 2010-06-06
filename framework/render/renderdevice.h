// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// File: renderdevice.h
//
// Copyright (C) Markus Buretorp
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

#ifndef FRAMEWORK_RENDERDEVICE_H
#define FRAMEWORK_RENDERDEVICE_H

#include <framework/base/class.h>
#include <framework/base/signal.h>
#include <framework/math/vec2.h>
#include <framework/math/vec3.h>
#include <framework/math/vec4.h>
#include <framework/math/mat4.h>
#include <framework/system/atomic.h>

class FImage;
class FTexture;
class FRenderBuffer;
class FRenderTarget;
class FRenderGeometry;

class CIndexBuffer;
class CVertexBuffer;
class CUniformBuffer;

// Flags
enum ERenderDeviceFlag
{
	RD_FLAG_NONE						= 0,
	RD_FLAG_FULLSCREEN					= F_BIT(0),
	RD_FLAG_MSAA_X1						= F_BIT(1),
	RD_FLAG_MSAA_X2						= F_BIT(2),
	RD_FLAG_MSAA_X4						= F_BIT(3),
};

// Render capabilities
enum ERenderDeviceCaps
{
	RD_CAPS_TESSELATION					= F_BIT(0),
};

// Device vendor
enum ERenderDeviceVendor
{
	RD_VENDOR_ATI,
	RD_VENDOR_INTEL,
	RD_VENDOR_NVIDIA,
	RD_VENDOR_UNKNOWN,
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

// Random constants
enum
{
	RD_MAX_TEXTUREBINDINGS				= 8,			// Maximum number of textures in a attrib
	RD_MAX_PARAMETERBINDINGS				= 2,			// Maximum number of constant buffer in a attrib
	RD_ZFMT_BIT							= 0x40			// Bit to indicate depth format
};

// Color formats
enum ERenderDeviceTexFormat
{
	RD_FMT_R8,											// Integer format
	RD_FMT_RGB8,										// Integer format
	RD_FMT_RGBA8,										// Integer format
	RD_FMT_RGB10_A2,									// Integer format
	RD_FMT_SRGB8,										// Integer format
	RD_FMT_SRGB8_A8,									// Integer format
	RD_FMT_R16F,										// Float format
	RD_FMT_R32F,										// Float format
	RD_FMT_RGBA16F,										// Float format
	RD_FMT_RGBA32F,										// Float format

	RD_ZFMT_Z16 = RD_ZFMT_BIT,							// 16-bit
	RD_ZFMT_Z24,										// 24-bit
	RD_ZFMT_Z32,										// 32-bit
	RD_ZFMT_Z24_S8,										// Interleaved depth (24-bit) and stencil (8-bit)
};

// Texture types
enum ERenderDeviceTexType
{
	RD_TEXTURE_2D,										// 2D texture
	RD_TEXTURE_3D,										// 3D texture
	RD_TEXTURE_CUBEMAP,									// Cube texture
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
	RD_COMPRESS_3DC,									// 3DC normal compression
};

// Primitives
enum ERenderDevicePrimitive
{
	RD_PRIMITIVE_LINE_LIST,
	RD_PRIMITIVE_TRIANGLE_LIST,
	RD_PRIMITIVE_TRIANGLE_STRIP,
};

// Raster modes
enum ERenderDeviceRasterMode
{
	RD_RASTERMODE_WIRE,
	RD_RASTERMODE_FILL,
};

// Tests
enum ERenderDeviceTest
{
	RD_TEST_LESS,
	RD_TEST_LESS_EQUAL,
	RD_TEST_EQUAL,
	RD_TEST_NOT_EQUAL,
	RD_TEST_GREATER,
	RD_TEST_GREATER_EQUAL,
	RD_TEST_ALWAYS,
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

// Blend operations
enum ERenderDeviceBlend
{
	RD_BLEND_ZERO,
	RD_BLEND_ONE,
	RD_BLEND_SRCCOLOR,
	RD_BLEND_INVSRCCOLOR,
	RD_BLEND_SRCALPHA,
	RD_BLEND_INVSRCALPHA,
	RD_BLEND_DESTCOLOR,
	RD_BLEND_INVDESTCOLOR,
	RD_BLEND_DESTALPHA,
	RD_BLEND_INVDESTALPHA,
};

// Blend modes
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

// Buffer usage
enum ERenderDeviceUsage
{
	RD_USAGE_STATIC,									// Static usage. Fill once render many
	RD_USAGE_DYNAMIC									// Dynamic usage. Fill many render many
};

// Vertex attributes (replace with strings?)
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

// Texture flags
enum FRD_TextureFlag
{
	RD_TEXTUREFLAG_SHADOWMAP			= F_BIT(0),		// Texture is shadow map
};

// Buffer flags
enum FRD_BufferFlag
{
	RD_BUFFERFLAG_FREESYSMEM			= F_BIT(0),		// Will automatically free system side memory after uploaded to adapter
};

// Buffer types
enum FRD_BufferType
{
	RD_BUFFER_INDEX,									// Index buffer
	RD_BUFFER_VERTEX,									// Vertex buffer
	RD_BUFFER_PARAMETER									// Shader parameters buffer
};

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Class:		FTextureHandle
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
class FRenderResource
{
	F_CLASS_COPYPROTECT(FRenderResource);

public:
	FRenderResource() { }
	virtual ~FRenderResource() { }
	virtual void OnDestroy() { }
};

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Class:		FRenderAttrib
// Description: Render attribute state. Need shrinkage
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
class FRenderAttrib
{
public:
	FRenderAttrib();
	~FRenderAttrib();

	// Set shader from hash
	void SetShader(uint32 Hash, uint32 Variation = 0);
	// Set shader from name (REMOVE)
	void SetShader(const char *pName, uint32 Variation = 0);
	// Set texture
	void SetTexture(int iBinding, FTexture *);
	// Sets depth-test mode
	void SetZTest(ERenderDeviceTest ZTest)						{ m_ZTest = ZTest; }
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
	void SetStencilTest(ERenderDeviceTest Test, int Ref, int Mask);
	// Sets stencil test mode for back faces
	void SetStencilTestBack(ERenderDeviceTest Test, int Ref, int Mask);
	// Sets stencil test mode for front faces
	void SetStencilTestFront(ERenderDeviceTest Test, int Ref, int Mask);
	// Sets stencil operation for both back and front faces
	void SetStencilOp(ERenderDeviceStencilOp StencilFail, ERenderDeviceStencilOp ZFail, ERenderDeviceStencilOp ZPass);
	// Sets stencil operator for back faces
	void SetStencilOpBack(ERenderDeviceStencilOp StencilFail, ERenderDeviceStencilOp ZFail, ERenderDeviceStencilOp ZPass);
	// Sets stencil operator for front faces
	void SetStencilOpFront(ERenderDeviceStencilOp StencilFail, ERenderDeviceStencilOp ZFail, ERenderDeviceStencilOp ZPass);
	// Set clip rect
	void SetClipRect(const ivec2 &Min, const ivec2 &Max);

	// Set vertex attribute stride
	void SetVertexStride(int Stride);
	// Set vertex attribute
	void SetVertexAttrib(ERenderDeviceVertexAttrib iAttrib, int ByteOffset, int nComp, ERenderDeviceDataType = RD_DATATYPE_FLOAT32);
	// Set uniform buffer (shader parameters)
	void SetUniformBuffer(int iIndex, CUniformBuffer *);
	// Set shader parameter buffer
	void SetShaderParameters(int iBinding, FRenderBuffer*);

	// Clear all texture slots
	void ClearTextures();
	// Clear all vertex attributes
	void ClearVertexAttribs();
	// Disables clip rect test
	void ClearClipRect();

public:
	CUniformBuffer* m_Uniforms[RD_MAX_PARAMETERBINDINGS];
	FRenderBuffer*	m_ParameterBuffers[RD_MAX_PARAMETERBINDINGS];
	FTexture*		m_Textures[RD_MAX_TEXTUREBINDINGS];
	uint32			m_VertexAttribs[RD_MAX_VERTEXATTRIB];
	int32			m_Shader				: 32;
	int32			m_ShaderVariation		: 32;
	uint16			m_VertexStride			: 12;
	uint64			m_ClipRect				: 48;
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

#ifdef F_CONF_DEBUG
	const char *m_pShaderName;
#endif
};

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Class:		FRenderDeviceStat
// Description: Render device stats
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
class FRenderDeviceStat
{
public:
	void Reset()
	{
		m_nBatches = 0;
		m_nTriangles = 0;
	}

	int32 m_nBatches;		// Number of draw calls
	int32 m_nTriangles;		// Number of triangles
};

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Class:		FRenderDevice
// Description: Render device abstraction layer
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
class FRenderDevice : public FClass
{
	F_CLASS_DECLARE(FRenderDevice, FClass);

public:
	// Initialize
	virtual bool Open(int Flags, int Width, int Height, const char *pName) pure;
	// Finalize
	virtual void Close() pure;
	// Wait for command buffer to be empty (for debugging purposes only)
	virtual void Wait() pure;
	// Page flip double buffers
	virtual void PageFlip() pure;

	// Loads all shaders from the specified path
	virtual void LoadShaders(const char *pPath) pure;
	// Reloads all loaded shaders
	virtual void ReloadShaders() pure;

	// Set viewport size
	virtual void SetViewport(const ivec2 &Position, const ivec2 &Dimensions) pure;
	// Set active render target
	virtual void SetRenderTarget(FRenderTarget *) pure;
	// Set backbuffer as active render target
	virtual void SetBackbuffer() pure;
	// Set color clear value
	virtual void SetColorClear(const vec4 &ClearColor) pure;
	// Set stencil clear value
	virtual void SetStencilClear(int Value) pure;

	// Clear buffers
	virtual void Clear(int ClearFlags) pure;
	// Render vertex buffer
	virtual void Render(const FRenderGeometry*, const FRenderAttrib*) pure;
	// Render vertex buffer
	virtual void Render(const CVertexBuffer *, const FRenderAttrib *, ERenderDevicePrimitive, int iFirst, int nCount) pure;
	// Render indexed vertex buffer
	virtual void Render(const CVertexBuffer *, const CIndexBuffer *, const FRenderAttrib *, int iFirst, int nCount) pure;

	// Allocates a new uniform buffer
	virtual CUniformBuffer* NewUniformBuffer() pure;

	// Returns true if the device is alive
	virtual bool IsAlive() const pure;
	// Returns the dimensions of the backbuffer
	virtual ivec2 GetBackbufferSize() const pure;
	// Returns the number of draw calls since the last page flip
	virtual const FRenderDeviceStat& GetStat() const pure;
	// Returns the backend vendor
	virtual ERenderDeviceVendor GetVendor() const pure;

	// Returns the number of bytes per pixel of specific color format
	static int GetFormatBytesPerPixel(ERenderDeviceTexFormat);

	// Resize signal
	FSignal1<FRenderDevice*> Signal_OnResize;
};
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Class:		FRenderDevice
// Description: Render device abstraction layer
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
class FRenderDevice_GL : public FRenderDevice
{
	F_CLASS_DECLARE(FRenderDevice_GL, FRenderDevice);

public:
	FRenderDevice_GL();
	~FRenderDevice_GL();

	bool Open(int Flags, int Width, int Height, const char *pName);
	void Close();
	void Wait();
	void PageFlip();

	void LoadShaders(const char *pPath);
	void ReloadShaders();

	void SetViewport(const ivec2 &Position, const ivec2 &Dimensions);
	void SetRenderTarget(FRenderTarget *);
	void SetBackbuffer();
	void SetColorClear(const vec4 &ClearColor);
	void SetStencilClear(int Value);

	void Clear(int ClearFlags);

	void Render(const FRenderGeometry*, const FRenderAttrib*);
	void Render(const CVertexBuffer*, const FRenderAttrib*, ERenderDevicePrimitive, int iFirst, int nCount);
	void Render(const CVertexBuffer*, const CIndexBuffer*, const FRenderAttrib*, int iFirst, int nCount);

	CUniformBuffer* NewUniformBuffer();

	bool IsAlive() const { return m_bAlive; }
	ivec2 GetBackbufferSize() const { return ivec2(m_Width, m_Height); }
	const FRenderDeviceStat& GetStat() const { return m_Stat; }
	ERenderDeviceVendor GetVendor() const { return ERenderDeviceVendor(m_Vendor); };

 	void OnContextResize(const ivec2 &Size);
	void OnContextDestroy();

	void AddToDeleteQueue(FRenderResource *);
	void ProcessDeleteQueue();

	static FRenderDevice_GL* GetInstance();
	static int TranslateUsage(ERenderDeviceUsage);
	static int TranslateDataType(ERenderDeviceDataType);
	static int TranslateClearFlags(int);
	static int TranslateStencilOp(ERenderDeviceStencilOp);
	static int TranslateStencilTest(ERenderDeviceTest);
	static int TranslateTexFormat(ERenderDeviceTexFormat);
	static int TranslateTexClamp(ERenderDeviceTexClamp);
	static int TranslateTexFilter(ERenderDeviceTexFilter);
	static int TranslateTexture(ERenderDeviceTexType);
	static int TranslatePrimitive(ERenderDevicePrimitive);
	static int TranslateBufferType(FRD_BufferType);

private:
	void ReplicateAttrib(const FRenderAttrib &, int VertexAttribOffset, bool bForce = false);

	void RefreshBuffer(FRenderBuffer*);
	void RefreshTexture(FTexture*);
	void RefreshRenderTarget(FRenderTarget*);

private:
	FArray<FRenderResource*> m_DeleteQueue;

	FRenderDeviceStat m_Stat;
	FRenderAttrib m_MirrorState;

	int16 m_Width;
	int16 m_Height;
	int16 m_Vendor;
	bool m_bAlive;

	struct SRD_ImplData* m_pImplData;
	static FRenderDevice_GL* ms_pPrimaryDeivce;
};

// ----------------------------------------------------------------
// Debugging
#ifdef F_CONF_RELEASE
	#define RD_CHECKERRORS
#else
	void RD_CheckErrors(const char *pFile, int Line);
	#define RD_CHECKERRORS RD_CheckErrors(__FILE__, __LINE__)
#endif

#endif
