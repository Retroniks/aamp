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
class CTexture;
class CIndexBuffer;
class CVertexBuffer;
class CUniformBuffer;
class CRenderTarget;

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
	RD_CAPS_TESSELATOR					= F_BIT(0),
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

// Color formats
enum ERenderDeviceFmtColor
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
	RD_MAX_TEXTUREBINDINGS				= 8,			// Maximum number of textures in a attrib
	RD_MAX_UNIFORMBINDINGS				= 2,			// Maximum number of uniform blocks in a attrib
};

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Class:		FTextureHandle
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
class FRenderResource
{
public:
	virtual ~FRenderResource() { }
	virtual void OnDestory() F_ATOMIC_POSTFN { }
};

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Class:		FTexture
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
class FTexture
{
	F_CLASS_COPYPROTECT(FTexture);

public:
	FTexture();
	virtual ~FTexture();

	// Creates a color texture
	void Create(const FImage &, ERenderDeviceTexFilter Filter, ERenderDeviceTexClamp Clamp);
	// Creates a color texture
	void Create(int Width, int Height, const void *pData, ERenderDeviceFmtColor Format, ERenderDeviceTexFilter Filter, ERenderDeviceTexClamp Clamp);
	// Creates a depth texture
	void CreateDepth(int Width, int Height, ERenderDeviceFmtDepth Format, ERenderDeviceTexFilter Filter, ERenderDeviceTexClamp Clamp);
	// Creates a shadow map
	void CreateShadowMap(int Width, int Height, ERenderDeviceFmtDepth Format, ERenderDeviceTexFilter Filter);

	// TBA
	int GetWidth() const { return m_Width; }
	// TBA
	int GetHeight() const { return m_Height; }
	// TBA
	ERenderDeviceFmtColor GetFormat() const { return (ERenderDeviceFmtColor)m_Format; }

	// ---------------------------------------------------------------~
	F_ATOMIC FRenderResource* m_pHandle;
	F_ATOMIC const void* m_pData;
	F_ATOMIC int32 m_bDirty;

private:
	int16 m_Width;
	int16 m_Height;

	ERenderDeviceTexClamp m_Clamp : 8;
	ERenderDeviceFmtColor m_Format : 8;
	ERenderDeviceTexFilter m_Filter : 8;
};

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Class:		FRenderTarget
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
class FRenderTarget
{
	F_CLASS_COPYPROTECT(FRenderTarget);

	enum
	{
		MAX_COLORATTACHMENTS = 8
	};

	struct LAttachment
	{
		FSharedPtr<FTexture> m_Texture;
	};

public:
	FRenderTarget();
	virtual ~FRenderTarget();

	// TBA
	void Create(int Width, int Height);
	// TBA
	void AddColorTexture(const FSharedPtr<FTexture> &);
	// TBA
	void AddDepthTexture(const FSharedPtr<FTexture> &);
	// TBA
	void AddDepthBuffer(ERenderDeviceFmtDepth);
	// TBA
	void AddStencilBuffer();

	F_ATOMIC int32 m_bDirty;

private:
	LAttachment m_ColorAttachments[MAX_COLORATTACHMENTS];
	LAttachment m_DepthAttachment;

	int32 m_Width;
	int32 m_Height;
	int32 m_nColorAttachments;
};

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Class:		FVertexBuffer
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
class FVertexBuffer
{
	F_CLASS_COPYPROTECT(FVertexBuffer);

public:
	FVertexBuffer();
	virtual ~FVertexBuffer();

	// Set vertex attribute stride
	void SetVertexStride(int Stride);
	// Set vertex attribute
	void SetVertexAttrib(ERenderDeviceVertexAttrib iAttrib, int ByteOffset, int nComp, ERenderDeviceDataType = RD_DATATYPE_FLOAT32);

private:
	int32 m_BufferID;
	int32 m_nDataBytes;
	const void* m_pData;

	ERenderDeviceUsage m_Usage;
	//ERenderDeviceBufferType m_Type;
};

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Class:		CRenderAttrib
// Description: Render attribute state. Need shrinkage
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
class CRenderAttrib
{
public:
	CRenderAttrib();
	~CRenderAttrib();

	// Set shader from hash
	void SetShader(uint32 Hash, uint32 Variation = 0);
	// Set shader from name (REMOVE)
	void SetShader(const char *pName, uint32 Variation = 0);
	// Set texture
	void SetTextureOld(int iSlot, CTexture *);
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

	// Clear all texture slots
	void ClearTextures();
	// Clear all vertex attributes
	void ClearVertexAttribs();
	// Disables clip rect test
	void ClearClipRect();

public:
	CUniformBuffer* m_Uniforms[RD_MAX_UNIFORMBINDINGS];
	CTexture*		m_TexturesOld[RD_MAX_TEXTUREBINDINGS];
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
// Class:		CRenderDeviceStat
// Description: Render device stats
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
class CRenderDeviceStat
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
// Class:		CRenderDevice
// Description: Render device abstraction layer
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
class CRenderDevice : public FClass
{
	F_CLASS_DECLARE(CRenderDevice, FClass);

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
	virtual void SetRenderTarget(const CRenderTarget &) pure;
	// Set backbuffer as active render target
	virtual void SetBackbuffer() pure;
	// Set color clear value
	virtual void SetColorClear(const vec4 &ClearColor) pure;
	// Set stencil clear value
	virtual void SetStencilClear(int Value) pure;

	// Clear buffers
	virtual void Clear(int ClearFlags) pure;
	// Render vertex buffer
	virtual void Render(const CVertexBuffer *, const CRenderAttrib &, ERenderDevicePrim, int iFirst, int nCount) pure;
	// Render indexed vertex buffer
	virtual void Render(const CVertexBuffer *, const CIndexBuffer *, const CRenderAttrib &, int iFirst, int nCount) pure;

	// Allocates a new texture
	virtual CTexture* NewTexture() pure;
	// Allocates a new render target
	virtual CRenderTarget* NewRenderTarget() pure;
	// Allocates a new index buffer
	virtual CIndexBuffer* NewIndexBuffer() pure;
	// Allocates a new vertex buffer
	virtual CVertexBuffer* NewVertexBuffer() pure;
	// Allocates a new uniform buffer
	virtual CUniformBuffer* NewUniformBuffer() pure;

	// Returns true if the device is alive
	virtual bool IsAlive() const pure;
	// Returns the dimensions of the backbuffer
	virtual ivec2 GetBackbufferSize() const pure;
	// Returns the number of draw calls since the last page flip
	virtual const CRenderDeviceStat& GetStat() const pure;
	// Returns the backend vendor
	virtual ERenderDeviceVendor GetVendor() const pure;

	// Returns the primary render device
	static CRenderDevice* GetPrimary();

	// Resize signal
	FSignal1<CRenderDevice*> Signal_OnResize;
};

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Class:		CTexture
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
class CTexture : public FClass
{
	F_CLASS_DECLARE(CTexture, FClass);

	typedef ERenderDeviceFmtColor EFmtColor;
	typedef ERenderDeviceTexClamp ETexClamp;
	typedef ERenderDeviceTexFilter ETexFilter;

public:
	// Creates a texture from a filename
	virtual bool Create(const FString &Filename, ETexFilter Filter, ETexClamp Clamp) pure;
	// Creates a texture from an image
	virtual bool Create(const FImage &Image, ETexFilter Filter, ETexClamp Clamp) pure;
	// Creates a texture from raw data
	virtual bool Create(int Width, int Height, const void *pData, EFmtColor Format, ETexFilter Filter, ETexClamp Clamp) pure;
	// Destroys the texture
	virtual void Destroy() pure;

	// Returns true if the texture is valid
	virtual bool IsValid() const pure;
	// Returns the width of the texture
	virtual int GetWidth()	const pure;
	// Returns the height of the texture
	virtual int	GetHeight()	const pure;
	// Returns the dimensions of the texture
	virtual ivec2 GetDimensions() const pure;
};

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Class:		CRenderDevice
// Description: Render device abstraction layer
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
class CRenderDevice_OpenGL : public CRenderDevice
{
	F_CLASS_DECLARE(CRenderDevice_OpenGL, CRenderDevice);

	friend class CTexture;
	friend class CRenderTarget;

public:
	CRenderDevice_OpenGL();
	~CRenderDevice_OpenGL();

	bool Open(int Flags, int Width, int Height, const char *pName);
	void Close();
	void Wait();
	void PageFlip();

	void LoadShaders(const char *pPath);
	void ReloadShaders();

	void SetViewport(const ivec2 &Position, const ivec2 &Dimensions);
	void SetRenderTarget(const CRenderTarget &);
	void SetBackbuffer();
	void SetColorClear(const vec4 &ClearColor);
	void SetStencilClear(int Value);

	void Clear(int ClearFlags);

	void Render(const CVertexBuffer *, const CRenderAttrib &, ERenderDevicePrim, int iFirst, int nCount);
	void Render(const CVertexBuffer *, const CIndexBuffer *, const CRenderAttrib &, int iFirst, int nCount);

	CTexture* NewTexture();
	CIndexBuffer* NewIndexBuffer();
	CVertexBuffer* NewVertexBuffer();
	CUniformBuffer* NewUniformBuffer();
	CRenderTarget* NewRenderTarget();

	bool IsAlive() const { return m_bAlive; }
	ivec2 GetBackbufferSize() const { return ivec2(m_Width, m_Height); }
	const CRenderDeviceStat& GetStat() const { return m_Stat; }
	ERenderDeviceVendor GetVendor() const { return ERenderDeviceVendor(m_Vendor); };

	static CRenderDevice_OpenGL* GetPrimary();

	void OnContextResize(const ivec2 &Size);
	void OnContextDestroy();

	static int TranslateUsage(ERenderDeviceUsage);
	static int TranslateDataType(ERenderDeviceDataType);
	static int TranslateClearFlags(int);
	static int TranslateStencilOp(ERenderDeviceStencilOp);
	static int TranslateStencilTest(ERenderDeviceTest);
	static int TranslateFmtColor(ERenderDeviceFmtColor);
	static int TranslateFmtDepth(ERenderDeviceFmtDepth);
	static int TranslateTexClamp(ERenderDeviceTexClamp);
	static int TranslateTexFilter(ERenderDeviceTexFilter);
	static int TranslateTexture(ERenderDeviceTexture);
	static int TranslatePrimitive(ERenderDevicePrim);

private:
	void ReplicateAttrib(const CRenderAttrib &, int VertexAttribOffset, bool bForce = false);

	void GL_CreateFBO(FRenderTarget *);
	void GL_CreateTexture(FTexture *);

private:
	bool m_bAlive;
	int16 m_Width;
	int16 m_Height;
	int16 m_Vendor;

	CRenderAttrib m_Attrib;
	CRenderDeviceStat m_Stat;

	struct SRD_ImplData* m_pImplData;
	static CRenderDevice_OpenGL* ms_pPrimaryDeivce;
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
