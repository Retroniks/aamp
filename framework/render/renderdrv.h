// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// File: renderdrv.h
//
// Copyright (C) Markus Buretorp
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

#pragma once

#include <framework/base/signal.h>
#include <framework/base/sys/atomic.h>
#include <framework/base/math/vec2.h>
#include <framework/base/math/vec3.h>
#include <framework/base/math/vec4.h>
#include <framework/base/math/mat4.h>
#include <framework/base/adt/smartptr.h>
#include <framework/drv/drv.h>
#include <framework/render/color.h>

class FImage;
class FString;
class FTexture;
class FRenderAttrib;
class FRenderBuffer;
class FRenderTarget;
class FRenderGeometry;
struct FRenderTargetInfo;

// Flags
enum ERenderDriverFlag
{
	RD_FLAG_FULLSCREEN					= F_BIT(0),
	RD_FLAG_MSAA_X1						= F_BIT(1),
	RD_FLAG_MSAA_X2						= F_BIT(2),
	RD_FLAG_MSAA_X4						= F_BIT(3),
};

// Render driver capabilities
enum ERenderDriverCapability
{
	RD_CAPABILITY_PROGRAM_GEOMETRY,											// Geometry program support
	RD_CAPABILITY_PROGRAM_TESSELLATION,										// Tessellation program support 
	RD_CAPABILITY_ALIGNMENT_INDEXBUFFER,									// All index buffers must be aligned to this value
	RD_CAPABILITY_ALIGNMENT_VERTEXBUFFER,									// All vertex buffers must be aligned to this value
	RD_CAPABILITY_ALIGNMENT_CONSTANTBUFFER,									// All constant buffers must be aligned to this value
};

// Device vendor
enum ERenderDriverVendor
{
	RD_VENDOR_ATI,
	RD_VENDOR_INTEL,
	RD_VENDOR_NVIDIA,
	RD_VENDOR_UNKNOWN,
};

// Clear flags
enum ERenderDriverClearFlag
{
	RD_CLEARFLAG_COLOR					= F_BIT(0),
	RD_CLEARFLAG_DEPTH					= F_BIT(1),
	RD_CLEARFLAG_STENCIL				= F_BIT(2),
};

// Cull mode
enum ERenderDriverCull
{
	RD_CULL_NEVER,
	RD_CULL_BACKFACE,
	RD_CULL_FRONTFACE,
};

// Random constants
enum
{
	RD_MAX_COLORATTACHMENTS				= 8,								// Maximum number of color attachments in a render target
	RD_MAX_TEXTUREBINDINGS				= 8,								// Maximum number of textures in a attrib struct
	RD_MAX_CONSTANTBINDINGS				= 2,								// Maximum number of constant buffers in a attrib struct
	RD_ZFMT_BIT							= 0x40								// Bit to indicate depth format
};

// Color formats
enum ERenderDriverTexFormat
{
	RD_FMT_R8,																// Integer format
	RD_FMT_RGB8,															// Integer format
	RD_FMT_RGBA8,															// Integer format
	RD_FMT_RGB10_A2,														// Integer format
	RD_FMT_SRGB8,															// Integer format
	RD_FMT_SRGB8_A8,														// Integer format
	RD_FMT_R16F,															// Float format
	RD_FMT_R32F,															// Float format
	RD_FMT_RGBA16F,															// Float format
	RD_FMT_RGBA32F,															// Float format

	RD_ZFMT_Z16 = RD_ZFMT_BIT,												// 16-bit
	RD_ZFMT_Z24,															// 24-bit
	RD_ZFMT_Z32,															// 32-bit
	RD_ZFMT_Z24_S8,															// Interleaved depth (24-bit) and stencil (8-bit)
};

// Texture types
enum ERenderDriverTexType
{
	RD_TEXTURE_2D,															// 2D texture
	RD_TEXTURE_3D,															// 3D texture
	RD_TEXTURE_CUBEMAP,														// Cube texture
};

// Texture clamp
enum ERenderDriverTexClamp
{
	RD_TEXTURE_CLAMP_NONE,													// No clamping so texture will repeat
	RD_TEXTURE_CLAMP_EDGE,													// Clamp texcoords to edges
};

// Texture filters
enum ERenderDriverTexFilter
{
	RD_TEXTURE_FILTER_MIPBIT			= 0x10, 							// Bit set if filter has mipmapping
	RD_TEXTURE_FILTER_NEAREST			= 0x01,								// Simple point sampling
	RD_TEXTURE_FILTER_NEAREST_MIPMAP	= 0x02 | RD_TEXTURE_FILTER_MIPBIT,	// Simple point sampling with interpolation
	RD_TEXTURE_FILTER_BILINEAR			= 0x04,								// Bilinear sampling
	RD_TEXTURE_FILTER_BILINEAR_MIPMAP	= 0x08 | RD_TEXTURE_FILTER_MIPBIT,	// Bilinear sampling with mipmap interpolation
};

// Primitives
enum ERenderDriverPrimitive
{
	RD_PRIMITIVE_LINE_LIST,
	RD_PRIMITIVE_POINT_LIST,
	RD_PRIMITIVE_TRIANGLE_LIST,
	RD_PRIMITIVE_TRIANGLE_STRIP,
};

// Raster modes
enum ERenderDriverRasterMode
{
	RD_RASTERMODE_WIRE,
	RD_RASTERMODE_FILL,
};

// Tests
enum ERenderDriverTest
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
enum ERenderDriverStencilOp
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
enum ERenderDriverBlend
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
enum ERenderDriverBlendMode
{
	RD_BLENDMODE_REPLACE,													// sc
	RD_BLENDMODE_ADD,														// sc + dc
	RD_BLENDMODE_SCREEN,													// sc + dc*(1-sc)
	RD_BLENDMODE_MODULATE,													// sc * dc
	RD_BLENDMODE_ALPHAADD,													// sc*sa + dc)
	RD_BLENDMODE_ALPHABLEND,												// sc*sa + dc*(1-sa)
	RD_BLENDMODE_ALPHABLEND_PREMULT,										// sc + dc*(1-sa)
};

// Data types
enum ERenderDriverDataType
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
enum ERenderDriverUsage
{
	RD_USAGE_STATIC,														// Static usage. Fill once render many
	RD_USAGE_DYNAMIC														// Dynamic usage. Fill many render many
};

// Vertex attributes
enum ERenderDriverVertexAttrib
{
	RD_VATTRIB_POSITION,													// "VPosition"
	RD_VATTRIB_NORMAL,														// "VNormal"
	RD_VATTRIB_TANGENT,														// "VTangent"
	RD_VATTRIB_TEXCOORD0,													// "VTexCoord0"
	RD_VATTRIB_TEXCOORD1,													// "VTexCoord1"
	RD_VATTRIB_COLOR,														// "VColor"
	RD_MAX_VATTRIB,
};

// Vertex attributes bits
enum ERenderDriverVertexAttribBit
{
	RD_VATTRIB_BIT_POSITION				= F_BIT(0),
	RD_VATTRIB_BIT_NORMAL				= F_BIT(1),
	RD_VATTRIB_BIT_TANGENT				= F_BIT(2),
	RD_VATTRIB_BIT_TEXCOORD0			= F_BIT(3),
	RD_VATTRIB_BIT_TEXCOORD1			= F_BIT(4),
	RD_VATTRIB_BIT_COLOR				= F_BIT(5)
};

// Texture flags
enum FRD_TextureFlag
{
	RD_TEXTURE_FLAG_SHADOWMAP			= F_BIT(0),							// Texture is shadow map
};

// Geometry flags
enum FRD_GeomeryFlag
{
	RD_GEOMETRY_FLAG_FREEBUFFERS		= F_BIT(0),							// Will free render buffers when destructed
};

// Buffer flags
enum FRD_BufferFlag
{
	RD_BUFFER_FLAG_FREESYSMEM			= F_BIT(0),							// Will free system side memory after uploaded to device
};

// Buffer types
enum FRD_BufferType
{
	RD_BUFFER_INDEX,														// Index buffer
	RD_BUFFER_VERTEX,														// Vertex buffer
	RD_BUFFER_CONSTANT														// Program constant buffer
};

enum FRenderDriverCommand
{
	RD_COMMAND_CHAIN,														// Chain of commands
	RD_COMMAND_CLEAR,														// Clear buffers
	RD_COMMAND_TARGET,														// Set render target
	RD_COMMAND_GEOMETRY,													// Render geometry
};

enum
{
	RD_SUBMIT_FLAG_SORT					= F_BIT(0),							// Sort commands on priority and attributes
};

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Class:		FRenderCommand
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
class FRenderCommand
{
public:
	// <x,y,w,h> 16-bit each
	uint64 m_Viewport;
	// Attributes, can be null
	FRenderAttrib const* m_pAttrib;
	// Command id
	FRenderDriverCommand m_Command : 16;
	// Priority
	uint16 m_Priority;
};

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Class:		FRenderCommand_Chain
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
class FRenderCommand_Chain : public FRenderCommand
{
public:
	FRenderCommand_Chain() { m_Command = RD_COMMAND_CHAIN; }

	void Add(FRenderCommand* pCmd)
	{
		F_ASSERT2(m_nCommands < m_nMaxCommands, "Command chain overrun");
		m_ppCommands[m_nCommands++] = pCmd;
	}

public:
	// Pointer to command list
	FRenderCommand** m_ppCommands;
	// Maximum number of commands that can be hold
	uint16 m_nMaxCommands;
	// Current number of commands
	uint16 m_nCommands;
};

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Class:		FRenderCommand_Clear
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
class FRenderCommand_Clear : public FRenderCommand
{
public:
	FRenderCommand_Clear() : m_Color(0U), m_Depth(1.0f), m_Stencil(0), m_ClearFlags(0) { m_Command = RD_COMMAND_CLEAR; }

	// Enable color-buffer clear
	void SetColorClear(const FColor& ClearTo)
	{
		m_Color = ClearTo;
		m_ClearFlags |= RD_CLEARFLAG_COLOR;
	}

	// Enable depth-buffer clear
	void SetDepthClear(fp32 ClearTo)
	{
		m_Depth = ClearTo;
		m_ClearFlags |= RD_CLEARFLAG_DEPTH;
	}

	// Enable stencil-buffer clear
	void SetStencilClear(uint8 ClearTo)
	{
		m_Stencil = ClearTo;
		m_ClearFlags |= RD_CLEARFLAG_STENCIL;
	}

public:
	// Clear color to clear to
	FColor m_Color;
	// Depth value to clear to
	fp32 m_Depth;
	// Stencil value to clear to
	uint8 m_Stencil;
	// What buffers to clear
	uint8 m_ClearFlags;
};

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Class:		FRenderCommand_Target
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
class FRenderCommand_Target : public FRenderCommand
{
public:
	FRenderCommand_Target() : m_pTarget(0x0) { FMemZero(m_ColorAttachmentMipLevel); m_Command = RD_COMMAND_TARGET; }

	// Set target to switch to
	void SetTarget(const FRenderTarget* pTarget) { m_pTarget = pTarget; }

public:
	// What render target to switch to
	FRenderTarget const* m_pTarget;
	// What mipmap level to render to (default 0)
	uint16 m_ColorAttachmentMipLevel[RD_MAX_COLORATTACHMENTS];
};

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Class:		FRenderCommand_Geometry
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
class FRenderCommand_Geometry : public FRenderCommand
{
public:
	FRenderCommand_Geometry() : m_pGeometry(0x0) { m_Command = RD_COMMAND_GEOMETRY; }

	// Set geometry
	void SetGeometry(const FRenderGeometry* pGeometry) { m_pGeometry = pGeometry; }
	// Set geometry
	void SetGeometry(const FRenderGeometry& rGeometry) { m_pGeometry = &rGeometry; }

	// Pointer to geometry
	FRenderGeometry const* m_pGeometry;
};

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Class:		FRenderResource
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
// Class:		FTexture
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
class FTexture : public FClass
{
	F_CLASS_DECLARE(FTexture, FClass);

public:
	FTexture();
	virtual ~FTexture();

	// Creates a color texture
	bool Create(const FImage&, ERenderDriverTexFilter Filter, ERenderDriverTexClamp Clamp);
	// Creates a color texture from file
	bool Create(const FString& Filename, ERenderDriverTexFilter Filter, ERenderDriverTexClamp Clamp);
	// Creates a texture
	void Create(int Width, int Height, const void* pData, ERenderDriverTexFormat Format, ERenderDriverTexFilter Filter, ERenderDriverTexClamp Clamp, int Flags = 0);
	// Destroys texture
	void Destroy();

	// Returns texture width
	int GetWidth() const { return m_Width; }
	// Returns texture height
	int GetHeight() const { return m_Height; }
	// Returns texture dimensions
	ivec2 GetDimensions() const { return ivec2(m_Width, m_Height); }
	// Returns true if this is a depth texture
	bool IsDepthTexture() const { return (m_Format & RD_ZFMT_BIT) != 0; }
	// Returns true if texture has mipmap filtering enabled
	inline bool HasMipmapFilter() const { return (m_Filter & RD_TEXTURE_FILTER_MIPBIT) != 0; }
	// Returns true if texture has bilinear filtering enabled
	inline bool HasBilinearFilter() const { return m_Filter == RD_TEXTURE_FILTER_BILINEAR || m_Filter == RD_TEXTURE_FILTER_BILINEAR_MIPMAP; }

public:
	FRenderResource* m_pResource;
	void* m_pData;

	int16 m_Width;
	int16 m_Height;
	int16 m_Flags;

	ERenderDriverTexFormat m_Format : 16;
	ERenderDriverTexFilter m_Filter : 8;
	ERenderDriverTexClamp m_Clamp : 8;
};

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Class:		FRenderBuffer
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
class FRenderBuffer
{
	F_CLASS_COPYPROTECT(FRenderBuffer);

	struct LBufferData
	{
		void* m_pSysMem;
		int32 m_ByteOffset;
		int32 m_ByteWidth;
	};

public:
	FRenderBuffer();
	~FRenderBuffer();

	// Create buffer
	void Create(FRD_BufferType BufferType, ERenderDriverUsage Usage, int Flags, int ByteWidth, void* pData = 0x0);
	// Create a subset buffer
	void Create(FRenderBuffer* pSuperBuffer, int ByteOffset, int ByteWidth);
	// Destroy buffer
	void Destroy();
	// Update buffer with some system memory data
	void Update(void* pData, int ByteOffset = 0, int ByteWidth = -1);

public:
	FRenderResource* m_pResource;
	FRenderBuffer* m_pSuperSet;	// If non-zero this buffer is a subset of a larger buffer
	LBufferData m_BufferData;	// Used to update buffer content

	ERenderDriverUsage m_Usage;
	FRD_BufferType m_Type;

	int32 m_ByteOffset;
	int32 m_ByteWidth;
	int16 m_Flags;
};

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Class:		FRenderGeometry
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
class FRenderGeometry
{
public:
	FRenderGeometry();
	~FRenderGeometry();

	// Set geometry and primitive topology
	void Create(ERenderDriverPrimitive, int Flags, FRenderBuffer* pVB, int Stride, int iFirst, int nCount);
	// Set geometry and primitive topology
	void Create(ERenderDriverPrimitive, int Flags, FRenderBuffer* pVB, FRenderBuffer* pIB, int Stride, int iFirst, int nCount);
	// Set vertex attribute
	void SetVertexAttrib(ERenderDriverVertexAttrib iAttrib, int ByteOffset, int nComponents, ERenderDriverDataType = RD_DATATYPE_FLOAT32);

	// Returns pointer to index buffer
	FRenderBuffer* GetIndexBuffer() { return m_pIB; }
	// Returns pointer to vertex buffer
	FRenderBuffer* GetVertexBuffer() { return m_pVB; }
	// Returns pointer to index buffer
	const FRenderBuffer* GetIndexBuffer() const { return m_pIB; }
	// Returns pointer to vertex buffer
	const FRenderBuffer* GetVertexBuffer() const { return m_pVB; }

public:
	ERenderDriverPrimitive m_Primitive;

	FRenderBuffer* m_pIB; // Index buffer
	FRenderBuffer* m_pVB; // Vertex buffer

	uint32 m_VertexAttribs[RD_MAX_VATTRIB];
	uint32 m_iFirst;
	uint32 m_nCount;
	uint16 m_Stride;
	uint16 m_Flags;
};

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Class:		FRenderTargetInfo
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
struct FRenderTargetInfo
{
	// Sets the mipmap level to render to
	int16 m_ColorAttachmentMipLevel[RD_MAX_COLORATTACHMENTS];
};

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Class:		FRenderTarget
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
class FRenderTarget
{
	F_CLASS_COPYPROTECT(FRenderTarget);

	struct LDepthAttachment
	{
		FRenderTarget* m_RenderTarget;
		FSharedPtr<FTexture> m_Texture;
	};

public:
	FRenderTarget();
	virtual ~FRenderTarget();

	// Create render target
	void Create(int Width, int Height);
	// Destroy render target
	void Destroy();
	// Attach a texture (color/depth/stencil)
	void AttachTexture(const FSharedPtr<FTexture>&);
	// Attach a texture (color/depth/stencil)
	void AttachTexture(ERenderDriverTexFormat Format, ERenderDriverTexFilter Filter, ERenderDriverTexClamp Clamp, int TextureFlags = 0);

	// Returns render target width
	int GetWidth() const { return m_Width; }
	// Returns render target height
	int GetHeight() const { return m_Height; }
	// Returns the number of color attachments
	int GetNumColorAttachments() const { return m_nColorAttachments; }
	// Returns render target dimensions
	ivec2 GetDimensions() const { return ivec2(m_Width, m_Height); }
	// Returns the color texture with specified index
	FTexture* GetColorAttachment(int iIndex);
	// Returns the depth texture if available
	FTexture* GetDepthAttachment();

public:
	FRenderResource* m_pResource;

	FSharedPtr<FTexture> m_ColorAttachments[RD_MAX_COLORATTACHMENTS];
	FSharedPtr<FTexture> m_DepthAttachment;

	int32 m_Width;
	int32 m_Height;
	int32 m_nColorAttachments;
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

	// Clear all texture slots
	void ClearTextures();
	// Disables clip rectangle test
	void ClearClipRect();

	// Set default values
	void SetDefault();
	// Set program from hash
	void SetProgram(uint32 Hash, uint32 Variation = 0);
	// Set program from name (REMOVE)
	void SetProgram(const char* pName, uint32 Variation = 0);
	// Set shader constants
	void SetProgramConstants(int iBinding, FRenderBuffer*);
	// Set texture
	void SetTexture(int iBinding, FTexture*);
	// Sets depth-test mode
	void SetZTest(ERenderDriverTest ZTest)						{ m_ZTest = ZTest; }
	// Sets face culling mode
	void SetFaceCull(ERenderDriverCull FaceCull)				{ m_FaceCull = FaceCull; }
	// Sets blend mode
	void SetBlendMode(ERenderDriverBlendMode BlendMode)			{ m_BlendMode = BlendMode;}
	// Sets raster mode
	void SetRasterMode(ERenderDriverRasterMode RasterMode)		{ m_RasterMode = RasterMode;}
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
	void SetStencilTest(ERenderDriverTest Test, int Ref, int Mask);
	// Sets stencil test mode for back faces
	void SetStencilTestBack(ERenderDriverTest Test, int Ref, int Mask);
	// Sets stencil test mode for front faces
	void SetStencilTestFront(ERenderDriverTest Test, int Ref, int Mask);
	// Sets stencil operation for both back and front faces
	void SetStencilOp(ERenderDriverStencilOp StencilFail, ERenderDriverStencilOp ZFail, ERenderDriverStencilOp ZPass);
	// Sets stencil operator for back faces
	void SetStencilOpBack(ERenderDriverStencilOp StencilFail, ERenderDriverStencilOp ZFail, ERenderDriverStencilOp ZPass);
	// Sets stencil operator for front faces
	void SetStencilOpFront(ERenderDriverStencilOp StencilFail, ERenderDriverStencilOp ZFail, ERenderDriverStencilOp ZPass);
	// Set clip rectangle
	void SetClipRect(const ivec2& Min, const ivec2& Max);
	// Set bit mask to enable/disable certain vertex attribute. Default is all bit set
	void SetVertexAttribBitMask(int BitMask)					{ m_VertexAttribBitMask = BitMask; }

public:
	FRenderBuffer* m_pProgramConstants[RD_MAX_CONSTANTBINDINGS];
	FTexture* m_pTextures[RD_MAX_TEXTUREBINDINGS];
	uint64 m_ClipRect				: 48;
	uint32 m_Program				: 32;
	uint32 m_ProgramVariation		: 32;
	uint32 m_StencilTestBack		: 20;			// Test  | (Ref<<4) | (Mask<<12)
	uint32 m_StencilTestFront		: 20;			// Test  | (Ref<<4) | (Mask<<12)
	uint32 m_StencilOpBack			: 16;			// SFail | (ZFail<<4) | (ZPass<<8)
	uint32 m_StencilOpFront			: 16;			// SFail | (ZFail<<4) | (ZPass<<8)
	uint32 m_StencilMask			: 8;
	uint32 m_DepthOffset			: 8;
	uint32 m_VertexAttribBitMask	: 8;
	uint32 m_BlendMode				: 4;
	uint32 m_ZTest					: 3;
	uint32 m_FaceCull				: 2;
	uint32 m_RasterMode				: 2;
	uint32 m_bWriteZ				: 1;
	uint32 m_bWriteColor			: 1;
	uint32 m_bStencil				: 1;

#ifdef F_CONF_DEBUG
	const char* m_pShaderName;
#endif
};

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Class:		FRenderDriverInfo
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
class FRenderDriverInfo
{
public:
	void Reset()
	{
		m_nBatches = 0;
		m_nTriangles = 0;
	}

	// Number of draw calls
	int32 m_nBatches;
	// Number of triangles
	int32 m_nTriangles;
};

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Class:		FRenderDriver
// Description: Render device abstraction layer
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
class FRenderDriver : public FDeviceDriver
{
	F_CLASS_DECLARE(FRenderDriver, FDeviceDriver);

public:
	// Initialize
	virtual bool Open(int Width, int Height, int Flags, const char* pName) pure;
	// Finalize
	virtual void Close() pure;

	// Loads all programs from the specified path
	virtual void LoadPrograms(const FString& Path) pure;
	// Reloads all loaded programs
	virtual void ReloadPrograms() pure;

	// Set viewport
	virtual void SetViewport(const ivec2& Position, const ivec2& Dimensions) pure; // REMOVE
	// Set active render target, pass null pointer to set backbuffer
	virtual void SetRenderTarget(FRenderTarget*, FRenderTargetInfo* = 0x0) pure; // REMOVE
	// Set color clear value
	virtual void SetColorClear(const vec4& ClearColor) pure; // REMOVE
	// Set stencil clear value
	virtual void SetStencilClear(int Value) pure; // REMOVE

	// Clear buffers
	virtual void Clear(int ClearFlags) pure; // REMOVE
	// Render vertex buffer
	virtual void Render(const FRenderGeometry*, const FRenderAttrib*) pure; // REMOVE
	// Generate mipmaps for the specified texture
	virtual void GenerateMips(FTexture*) pure; // REMOVE

	// Submit command buffer
	virtual void Submit(FRenderCommand* pCommands, int nCommands, int Flags) pure;
	// Page flip at end of frame
	virtual void PageFlip() pure;

	// Returns true if the device is responding correctly
	virtual bool IsResponding() const pure;
	// Returns the value of the specified capability
	virtual int GetCapability(ERenderDriverCapability) pure;
	// Returns the dimensions of the backbuffer
	virtual ivec2 GetBackbufferDimensions() const pure;
	// Returns the backend vendor
	virtual ERenderDriverVendor GetVendor() const pure;
	// Returns the number of draw calls since the last page flip
	virtual const FRenderDriverInfo& GetInfo() const pure;

	// Returns the number of bytes per texel of specific color format
	static int GetFormatTexelSize(ERenderDriverTexFormat);

	// Resize signal
	FSignal1<FRenderDriver*> Signal_OnResize;
};

typedef FWeakPtr<FTexture> FTextureWP;
typedef FSharedPtr<FTexture> FTextureSP;
typedef FWeakPtr<FRenderTarget> FRenderTargetWP;
typedef FSharedPtr<FRenderTarget> FRenderTargetSP;

// ----------------------------------------------------------------
// Debugging
#ifdef F_CONF_RELEASE
#define RD_CHECKERRORS
#else
void RD_CheckErrors(const char* pFile, int Line);
#define RD_CHECKERRORS RD_CheckErrors(__FILE__, __LINE__)
#endif
