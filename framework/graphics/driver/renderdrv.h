// ----------------------------------------------------------------
// File: renderdrv.h
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#pragma once

#include <framework/base/math/vec2.h>
#include <framework/base/math/vec3.h>
#include <framework/base/math/mat4.h>
#include <framework/base/types/sharedptr.h>
#include <framework/graphics/util/color.h>
#include <framework/driver/devicedriver.h>

class FBitmap;
class FString;
class FTexture;
class FRenderAttrib;
class FRenderBuffer;
class FRenderTarget;
class FRenderGeometry;
struct FRenderTargetInfo;

// Flags
enum FRenderFlag
{
	F_RENDER_FLAG_FULLSCREEN			= F_BIT(0),
	F_RENDER_FLAG_MSAA_X1				= F_BIT(1),
	F_RENDER_FLAG_MSAA_X2				= F_BIT(2),
	F_RENDER_FLAG_MSAA_X4				= F_BIT(3),
};

// Attribute flags
enum FRenderAttribFlag
{
	F_RENDER_ATTRIBFLAG_CLIPPLANE0		= F_BIT(0),							// Clip plane 0
	F_RENDER_ATTRIBFLAG_CLIPPLANE1		= F_BIT(1),							// Clip plane 1
};

// Driver features
enum FRenderFeature
{
	F_RENDER_FEATURE_PROGRAM_GEOMETRY,										// Geometry program support
	F_RENDER_FEATURE_PROGRAM_TESSELLATION,									// Tessellation program support 
	F_RENDER_FEATURE_ALIGNMENT_INDEXBUFFER,									// All index buffers must be aligned to this value
	F_RENDER_FEATURE_ALIGNMENT_VERTEXBUFFER,								// All vertex buffers must be aligned to this value
	F_RENDER_FEATURE_ALIGNMENT_CONSTANTBUFFER,								// All constant buffers must be aligned to this value
	F_RENDER_FEATURE_HARDWARE_PCF,											// Supports hardware shadow map PCF
};

// Device vendor
enum FRenderDeviceVendor
{
	F_RENDER_VENDOR_ATI,
	F_RENDER_VENDOR_INTEL,
	F_RENDER_VENDOR_NVIDIA,
	F_RENDER_VENDOR_UNKNOWN,
};

// Clear flags
enum FRenderClearFlag
{
	F_RENDER_CLEARFLAG_COLOR			= F_BIT(0),
	F_RENDER_CLEARFLAG_DEPTH			= F_BIT(1),
	F_RENDER_CLEARFLAG_STENCIL			= F_BIT(2),
};

// Cull mode
enum FRenderFaceCull
{
	F_RENDER_FACECULL_NEVER,
	F_RENDER_FACECULL_BACKFACE,
	F_RENDER_FACECULL_FRONTFACE,
};

// Random constants
enum
{
	F_RENDER_MAX_COLORATTACHMENTS		= 8,								// Maximum number of color attachments in a render target
	F_RENDER_MAX_TEXTUREBINDINGS		= 8,								// Maximum number of textures in a attrib struct
	F_RENDER_MAX_CONSTANTBINDINGS		= 2,								// Maximum number of constant buffers in a attrib struct
	R_RENDER_ZFMT_BIT					= 0x40,								// Bit to indicate depth format
	F_RENDER_MIPMAP_BIT					= 0x20,								// Bit set if filter has mipmapping
};

// Texture formats
enum FRenderTextureFormat
{
	F_RENDER_TEXTURE_FMT_R8,												// Integer format
	F_RENDER_TEXTURE_FMT_RGB8,												// Integer format
	F_RENDER_TEXTURE_FMT_RGBA8,												// Integer format
	F_RENDER_TEXTURE_FMT_RGB10_A2,											// Integer format
	F_RENDER_TEXTURE_FMT_SRGB8,												// Integer format
	F_RENDER_TEXTURE_FMT_SRGB8_A8,											// Integer format
	F_RENDER_TEXTURE_FMT_R16F,												// Float format
	F_RENDER_TEXTURE_FMT_R32F,												// Float format
	F_RENDER_TEXTURE_FMT_RGB16F,											// Float format
	F_RENDER_TEXTURE_FMT_RGBA16F,											// Float format
	F_RENDER_TEXTURE_FMT_R11F_G11F_B10F,									// Float format
	
	F_RENDER_TEXTURE_FMT_Z16 = R_RENDER_ZFMT_BIT,							// 16-bit depth
	F_RENDER_TEXTURE_FMT_Z24,												// 24-bit depth
	F_RENDER_TEXTURE_FMT_Z32,												// 32-bit depth
	F_RENDER_TEXTURE_FMT_Z24_S8,											// 24-bit depth + 8-bit stencil
};

// Texture types
enum FRenderTextureType
{
	F_RENDER_TEXTURE_2D,													// 2D texture
	F_RENDER_TEXTURE_3D,													// 3D texture
	F_RENDER_TEXTURE_CUBEMAP,												// Cube texture
};

// Texture clamp
enum FRenderTextureClamp
{
	F_RENDER_TEXTURE_CLAMP_NONE,											// No clamping so texture will repeat
	F_RENDER_TEXTURE_CLAMP_EDGE,											// Clamp texcoords to edges
};

// Texture filters
enum FRenderTextureFilter
{
	F_RENDER_TEXTURE_FILTER_NEAREST			= 0x01,							// Simple point sampling
	F_RENDER_TEXTURE_FILTER_NEAREST_MIPMAP	= 0x02 | F_RENDER_MIPMAP_BIT,	// Simple point sampling with linear mipmap sampling
	F_RENDER_TEXTURE_FILTER_BILINEAR		= 0x04,							// Bilinear sampling
	F_RENDER_TEXTURE_FILTER_BILINEAR_MIPMAP	= 0x08 | F_RENDER_MIPMAP_BIT,	// Bilinear sampling with linear mipmap sampling
	F_RENDER_TEXTURE_FILTER_SHADOW			= 0x10,							// Hardware PCF if available
};

// Primitives
enum FRenderPrimitive
{
	F_RENDER_PRIMITIVE_LINE_LIST,
	F_RENDER_PRIMITIVE_POINT_LIST,
	F_RENDER_PRIMITIVE_TRIANGLE_LIST,
	F_RENDER_PRIMITIVE_TRIANGLE_STRIP,
};

// Raster modes
enum FRenderRasterMode
{
	F_RENDER_RASTERMODE_WIRE,
	F_RENDER_RASTERMODE_FILL,
};

// Tests
enum FRenderTest
{
	F_RENDER_TEST_LESS,
	F_RENDER_TEST_LESS_EQUAL,
	F_RENDER_TEST_EQUAL,
	F_RENDER_TEST_NOT_EQUAL,
	F_RENDER_TEST_GREATER,
	F_RENDER_TEST_GREATER_EQUAL,
	F_RENDER_TEST_ALWAYS,
};

// Stencil operations
enum FRenderStencilOp
{
	F_RENDER_STENCILOP_ZERO,
	F_RENDER_STENCILOP_KEEP,
	F_RENDER_STENCILOP_REPLACE,
	F_RENDER_STENCILOP_INCR,
	F_RENDER_STENCILOP_DECR,
	F_RENDER_STENCILOP_INCR_WRAP,
	F_RENDER_STENCILOP_DECR_WRAP,
	F_RENDER_STENCILOP_INVERT,
};

// Blend operations
enum FRenderBlendOp
{
	F_RENDER_BLEND_ZERO,
	F_RENDER_BLEND_ONE,
	F_RENDER_BLEND_SRCCOLOR,
	F_RENDER_BLEND_INVSRCCOLOR,
	F_RENDER_BLEND_SRCALPHA,
	F_RENDER_BLEND_INVSRCALPHA,
	F_RENDER_BLEND_DESTCOLOR,
	F_RENDER_BLEND_INVDESTCOLOR,
	F_RENDER_BLEND_DESTALPHA,
	F_RENDER_BLEND_INVDESTALPHA,
};

// Blend modes
enum FRenderBlendMode
{
	F_RENDER_BLENDMODE_REPLACE,												// sc
	F_RENDER_BLENDMODE_ADD,													// sc + dc
	F_RENDER_BLENDMODE_SCREEN,												// sc + dc*(1-sc)
	F_RENDER_BLENDMODE_MODULATE,											// sc * dc
	F_RENDER_BLENDMODE_ALPHAADD,											// sc*sa + dc)
	F_RENDER_BLENDMODE_ALPHABLEND,											// sc*sa + dc*(1-sa)
	F_RENDER_BLENDMODE_ALPHABLEND_PREMULT,									// sc + dc*(1-sa)
};

// Data types
enum FRenderDataType
{
	F_RENDER_DATATYPE_INT8,
	F_RENDER_DATATYPE_INT16,
	F_RENDER_DATATYPE_INT32,
	F_RENDER_DATATYPE_UINT8,
	F_RENDER_DATATYPE_UINT16,
	F_RENDER_DATATYPE_UINT32,
	F_RENDER_DATATYPE_FLOAT32,
};

// Buffer usage
enum FRenderUsage
{
	F_RENDER_USAGE_STATIC,													// Static usage. Fill once render many
	F_RENDER_USAGE_DYNAMIC													// Dynamic usage. Fill many render many
};

// Vertex attributes
enum FRenderVertexAttrib
{
	F_RENDER_VATTRIB_POSITION,												// "VPosition"
	F_RENDER_VATTRIB_NORMAL,												// "VNormal"
	F_RENDER_VATTRIB_TANGENT,												// "VTangent"
	F_RENDER_VATTRIB_TEXCOORD0,												// "VTexCoord0"
	F_RENDER_VATTRIB_TEXCOORD1,												// "VTexCoord1"
	F_RENDER_VATTRIB_COLOR,													// "VColor"
	F_RENDER_MAX_VATTRIB,
};

// Vertex attributes bits
enum FRenderVertexAttribBit
{
	F_RENDER_VATTRIB_BIT_POSITION			= F_BIT(0),
	F_RENDER_VATTRIB_BIT_NORMAL				= F_BIT(1),
	F_RENDER_VATTRIB_BIT_TANGENT			= F_BIT(2),
	F_RENDER_VATTRIB_BIT_TEXCOORD0			= F_BIT(3),
	F_RENDER_VATTRIB_BIT_TEXCOORD1			= F_BIT(4),
	F_RENDER_VATTRIB_BIT_COLOR				= F_BIT(5)
};

// Texture flags
enum FRenderTextureFlag
{
	F_RENDER_TEXTURE_FLAG_SHADOWMAP			= F_BIT(0),						// Texture is shadow map
};

// Buffer types
enum FRenderBufferType
{
	F_RENDER_BUFFER_UNASSIGNED,												// Used for initialization only
	F_RENDER_BUFFER_INDEX,													// Index buffer
	F_RENDER_BUFFER_VERTEX,													// Vertex buffer
	F_RENDER_BUFFER_CONSTANT,												// Program constants
	F_RENDER_BUFFER_STORAGE													// Program storage
};

// How to treat local data (system memory) after uploaded to render device
enum FRenderLocalDataUsage
{
	F_RENDER_LOCALDATA_STATIC,												// Data is considered static and available through the entire program
	F_RENDER_LOCALDATA_COPY,												// Copy data before using it (scoped heap allocation)
	F_RENDER_LOCALDATA_FREE,												// Free data when done (heap allocation without an associated free)
};

// Commands
enum FRenderCommandType
{
	F_RENDER_COMMAND_CHAIN,													// Chain of commands
	F_RENDER_COMMAND_CLEAR,													// Clear buffers
	F_RENDER_COMMAND_TARGET,												// Set render target
	F_RENDER_COMMAND_GEOMETRY,												// Render geometry
};

// Flags passed to Submit function
enum
{
	F_RENDER_SUBMIT_FLAG_NOSORT				= F_BIT(0),						// Sort commands on priority and attributes
};

// ----------------------------------------------------------------
// Class:		FRenderCommand
// Description: N/A
// ----------------------------------------------------------------
struct FRenderCommand
{
	FRenderCommand() : m_Viewport(0), m_Priority(0) { }

	void SetPriority(int32 Priority) { m_Priority = Priority; }
	void SetAttrib(FRenderAttrib* pAttrib) { m_pAttrib = pAttrib; }

	// Attributes, can be null
	FRenderAttrib const* m_pAttrib;
	// Viewport <x,y,w,h> 15-bit each, 4-bits for flags
	union
	{
		uint64 m_Viewport;
		struct
		{
			uint32 m_ViewportX : 15;
			uint32 m_ViewportY : 15;
			uint32 m_ViewportW : 15;
			uint32 m_ViewportH : 15;
			uint32 m_ViewportOriginTopLeft : 1;
			uint32 m_ViewportUnsued : 3;
		};
	};
	// Priority
	int32 m_Priority;
	// Command id
	FRenderCommandType m_Type : 4;
};

// ----------------------------------------------------------------
// Class:		FRenderCommand_Chain
// Description: N/A
// ----------------------------------------------------------------
struct FRenderCommand_Chain : public FRenderCommand
{
	FRenderCommand_Chain() { m_Type = F_RENDER_COMMAND_CHAIN; }

	void Add(FRenderCommand* pCmd)
	{
		F_ASSERT2(m_nCommands < m_nMaxCommands, "Command chain overrun");
		m_ppCommands[m_nCommands++] = pCmd;
	}

	// Pointer to command list
	FRenderCommand** m_ppCommands;
	// Maximum number of commands that can be hold
	uint16 m_nMaxCommands;
	// Current number of commands
	uint16 m_nCommands;
};

// ----------------------------------------------------------------
// Class:		FRenderCommand_Clear
// Description: N/A
// ----------------------------------------------------------------
struct FRenderCommand_Clear : public FRenderCommand
{
	FRenderCommand_Clear() : m_ClearFlags(0) { m_Type = F_RENDER_COMMAND_CLEAR; }

	// Enable color-buffer clear
	void EnableColorClear(const FColor128f& ClearTo)
	{
		m_Color = ClearTo;
		m_ClearFlags |= F_RENDER_CLEARFLAG_COLOR;
	}

	// Enable depth-buffer clear
	void EnableDepthClear(fp32 ClearTo)
	{
		m_Depth = ClearTo;
		m_ClearFlags |= F_RENDER_CLEARFLAG_DEPTH;
	}

	// Enable stencil-buffer clear
	void EnableStencilClear(uint8 ClearTo)
	{
		m_Stencil = ClearTo;
		m_ClearFlags |= F_RENDER_CLEARFLAG_STENCIL;
	}

	// Clear color to clear to
	FColor128f m_Color;
	// Depth value to clear to
	fp32 m_Depth;
	// Stencil value to clear to
	uint8 m_Stencil;
	// What buffers to clear
	uint8 m_ClearFlags;
};

// ----------------------------------------------------------------
// Class:		FRenderCommand_Target
// Description: N/A
// ----------------------------------------------------------------
struct FRenderCommand_Target : public FRenderCommand
{
	FRenderCommand_Target() : m_pTarget(nullptr), m_ColorAttachmentMipLevel(0) { m_Type = F_RENDER_COMMAND_TARGET; }

	// Set target to switch to
	void SetTarget(FRenderTarget* pTarget) { m_pTarget = pTarget; }

	// What render target to switch to
	FRenderTarget* m_pTarget;
	// What mipmap level to render to (default 0)
	uint16 m_ColorAttachmentMipLevel;
};

// ----------------------------------------------------------------
// Class:		FRenderCommand_Geometry
// Description: N/A
// ----------------------------------------------------------------
struct FRenderCommand_Geometry : public FRenderCommand
{
	FRenderCommand_Geometry() : m_pGeometry(nullptr) { m_Type = F_RENDER_COMMAND_GEOMETRY; }

	// Set geometry
	void SetGeometry(const FRenderGeometry* pGeometry) { m_pGeometry = pGeometry; }
	// Set geometry
	void SetGeometry(const FRenderGeometry& rGeometry) { m_pGeometry = &rGeometry; }

	// Pointer to geometry
	FRenderGeometry const* m_pGeometry;
};

// ----------------------------------------------------------------
// Class:		FRenderBackendResource
// Description: N/A
// ----------------------------------------------------------------
class FRenderBackendResource
{
	F_DISALLOW_COPY_AND_ASSIGN(FRenderBackendResource);

public:
	FRenderBackendResource() { }
	virtual ~FRenderBackendResource() { }
	virtual void OnDestroy() { }
};

// ----------------------------------------------------------------
// Class:		FTexture
// Description: N/A
// ----------------------------------------------------------------
class FTexture : public FClass
{
	F_CLASS_DECLARE(FTexture, FClass);

public:
	FTexture();
	virtual ~FTexture();

	// Creates a color texture
	bool Create(const FBitmap&, FRenderTextureFilter Filter, FRenderTextureClamp Clamp);
	// Creates a color texture from file
	bool Create(const FString& Filename, FRenderTextureFilter Filter, FRenderTextureClamp Clamp);
	// Creates a texture
	void Create(int Width, int Height, const void* pData, FRenderTextureFormat Format, FRenderTextureFilter Filter, FRenderTextureClamp Clamp, int Flags = 0);
	// Destroys texture
	void Destroy();

	// Returns texture width
	int GetWidth(int iMipmap = 0) const { return m_Width >> iMipmap; }
	// Returns texture height
	int GetHeight(int iMipmap = 0) const { return m_Height >> iMipmap; }
	// Returns texture dimensions
	ivec2 GetDimensions(int iMipmap = 0) const { return ivec2(GetWidth(iMipmap), GetHeight(iMipmap)); }
	// Returns true if this is a depth texture
	bool IsDepthTexture() const { return (m_Format & R_RENDER_ZFMT_BIT) != 0; }
	// Returns true if texture has mipmap filtering enabled
	bool HasMipmapFilter() const { return (m_Filter & F_RENDER_MIPMAP_BIT) != 0; }
	// Returns true if texture has bilinear filtering enabled
	bool HasBilinearFilter() const { return m_Filter == F_RENDER_TEXTURE_FILTER_BILINEAR || m_Filter == F_RENDER_TEXTURE_FILTER_BILINEAR_MIPMAP; }

	// Sets the linear average color
	void SetLinearAverage(const FColor128f& LinearAverage) { m_LinearAverage = LinearAverage; }
	// Returns the linear average color (if calculated)
	FColor128f GetLinearAverage() const { return m_LinearAverage; }
	// For fetching a texel on the CPU. This will not work if the texture have been used for rendering
	vec3 FetchTexel(fp32 u, fp32 v) const;

public:
	FAtomicPointer m_pLocalData;
	FRenderBackendResource* m_pResource;

	FColor128f m_LinearAverage;
	int16 m_Width;
	int16 m_Height;
	int16 m_Flags;

	FRenderTextureFormat m_Format : 16;
	FRenderTextureFilter m_Filter : 8;
	FRenderTextureClamp m_Clamp : 8;
};

// ----------------------------------------------------------------
// Class:		FRenderBuffer
// Description: N/A
// ----------------------------------------------------------------
class FRenderBuffer
{
	F_DISALLOW_COPY_AND_ASSIGN(FRenderBuffer);

	struct LPendingUpdate
	{
		FAtomicPointer m_pLocalData;
		int32 m_ByteOffset;
		int32 m_ByteWidth;
		bool m_bNeedFree;
	};

public:
	FRenderBuffer();
	~FRenderBuffer();

	// Create buffer
	void Create(FRenderBufferType Type, FRenderUsage Usage, int ByteWidth);
	// Create a reference to a larger buffer
	void Create(FRenderBuffer* pReferenceBuffer, int ByteOffset, int ByteWidth);
	// Destroy buffer
	void Destroy();
	// Update buffer from system memory data
	void Update(FRenderLocalDataUsage LocalDataUsage, const void* pLocalData, int ByteOffset = 0, int ByteWidth = -1);

public:
	FRenderBackendResource* m_pResource;
	// If non-zero this buffer is a subset of a larger buffer
	FRenderBuffer* m_pReferenceBuffer;
	// Used to update buffer content
	LPendingUpdate m_PendingUpdate;

	FRenderUsage m_Usage;
	FRenderBufferType m_Type;

	int32 m_ByteOffset;
	int32 m_ByteWidth;
};

// ----------------------------------------------------------------
// Class:		FRenderGeometry
// Description: N/A
// ----------------------------------------------------------------
class FRenderGeometry
{
	F_DISALLOW_COPY_AND_ASSIGN(FRenderGeometry);

public:
	FRenderGeometry();
	~FRenderGeometry();

	// Set geometry and primitive topology
	void Create(FRenderPrimitive, FRenderBuffer* pVB, bool bFreeBuffers, int Stride, int iFirst, int nCount);
	// Set geometry and primitive topology
	void Create(FRenderPrimitive, FRenderBuffer* pVB, FRenderBuffer* pIB, bool bFreeBuffers, int Stride, int iFirst, int nCount);
	// Destroy geometry
	void Destroy();
	// Declare vertex attribute properties
	void DeclareVertexAttrib(FRenderVertexAttrib iAttrib, int ByteOffset, int nComponents, FRenderDataType = F_RENDER_DATATYPE_FLOAT32);

	// Returns pointer to index buffer
	FRenderBuffer* GetIndexBuffer() { return m_pIB; }
	// Returns pointer to vertex buffer
	FRenderBuffer* GetVertexBuffer() { return m_pVB; }
	// Returns pointer to index buffer
	const FRenderBuffer* GetIndexBuffer() const { return m_pIB; }
	// Returns pointer to vertex buffer
	const FRenderBuffer* GetVertexBuffer() const { return m_pVB; }
	// Returns true if this geometry structure is empty
	bool IsEmpty() const { return m_nCount == 0; }

public:
	FRenderBackendResource* m_pResource;
	FRenderPrimitive m_Primitive;

	FRenderBuffer* m_pIB; // Index buffer
	FRenderBuffer* m_pVB; // Vertex buffer

	uint32 m_VertexAttribs[F_RENDER_MAX_VATTRIB];
	uint32 m_iFirst;
	uint32 m_nCount;
	uint16 m_Stride;
	bool m_bFreeBuffers;
};

// ----------------------------------------------------------------
// Class:		FRenderTarget
// Description: N/A
// ----------------------------------------------------------------
class FRenderTarget
{
	F_DISALLOW_COPY_AND_ASSIGN(FRenderTarget);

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
	void AttachTexture(FRenderTextureFormat Format, FRenderTextureFilter Filter, FRenderTextureClamp Clamp, int TextureFlags = 0);

	// Returns render target width
	int GetWidth(int iMipmap = 0) const { return m_Width >> iMipmap; }
	// Returns render target height
	int GetHeight(int iMipmap = 0) const { return m_Height >> iMipmap; }
	// Returns the number of color attachments
	int GetNumColorAttachments() const { return m_nColorAttachments; }
	// Returns render target dimensions
	ivec2 GetDimensions() const { return ivec2(m_Width, m_Height); }
	// Returns the color texture with specified index
	FTexture* GetColorAttachment(int iIndex);
	// Returns the depth texture if available
	FTexture* GetDepthAttachment();

public:
	FRenderBackendResource* m_pResource;

	FSharedPtr<FTexture> m_ColorAttachments[F_RENDER_MAX_COLORATTACHMENTS];
	FSharedPtr<FTexture> m_DepthAttachment;

	int32 m_Width;
	int32 m_Height;
	int32 m_nColorAttachments;
};

// ----------------------------------------------------------------
// Class:		FRenderAttrib
// Description: Render attribute state. Need shrinkage
// ----------------------------------------------------------------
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
	// Set program
	void SetProgram(const FStringHash& Name, uint32 Variation = 0);
	// Set program constants
	void SetProgramConstants(int iBinding, FRenderBuffer*);
	// Set texture
	void SetTexture(int iBinding, const FTexture*);
	// Sets depth-test mode
	void SetZTest(FRenderTest ZTest) { m_ZTest = ZTest; }
	// Sets face culling mode
	void SetFaceCull(FRenderFaceCull FaceCull) { m_FaceCull = FaceCull; }
	// Sets blend mode
	void SetBlendMode(FRenderBlendMode BlendMode) { m_BlendMode = BlendMode;}
	// Sets raster mode
	void SetRasterMode(FRenderRasterMode RasterMode) { m_RasterMode = RasterMode;}
	// Sets depth offset values (0 - 15)
	void SetDepthOffset(int Factor, int Units) { m_DepthOffset = (Factor<<4) | Units; }
	// Enables or disables writes to the depth buffer
	void SetZWrite(bool bWriteZ) { m_bWriteZ = bWriteZ; }
	// Enables or disables writes to the color buffer
	void SetColorWrite(bool bWriteColor) { m_bWriteColor = bWriteColor; }
	// Enables or disables the stencil buffer
	void SetStencil(bool bStencil) { m_bStencil = bStencil; }
	// Sets stencil mask to	enable and disable writing of individual bits
	void SetStencilMask(uint8 Mask) { m_StencilMask = Mask; }
	// Sets stencil test mode for both back and front faces
	void SetStencilTest(FRenderTest Test, int Ref, int Mask);
	// Sets stencil test mode for back faces
	void SetStencilTestBack(FRenderTest Test, int Ref, int Mask);
	// Sets stencil test mode for front faces
	void SetStencilTestFront(FRenderTest Test, int Ref, int Mask);
	// Sets stencil operation for both back and front faces
	void SetStencilOp(FRenderStencilOp StencilFail, FRenderStencilOp ZFail, FRenderStencilOp ZPass);
	// Sets stencil operator for back faces
	void SetStencilOpBack(FRenderStencilOp StencilFail, FRenderStencilOp ZFail, FRenderStencilOp ZPass);
	// Sets stencil operator for front faces
	void SetStencilOpFront(FRenderStencilOp StencilFail, FRenderStencilOp ZFail, FRenderStencilOp ZPass);
	// Set scissor rectangle
	void SetScissorRect(const ivec2& Min, const ivec2& Max);
	// Set bit mask to enable/disable certain vertex attribute. Default is all bit set
	void SetVertexAttribUsageMask(int Mask) { m_VertexAttribUsageMask = Mask; }
	// Enable flag
	void Enable(FRenderAttribFlag Flag) { m_Flags |= Flag; }
	// Disable flag
	void Disable(FRenderAttribFlag Flag) { m_Flags &= ~Flag; }

public:
	FRenderBuffer* m_pProgramConstants[F_RENDER_MAX_CONSTANTBINDINGS];
	FTexture* m_pTextures[F_RENDER_MAX_TEXTUREBINDINGS];
	FStringHash m_Program;
	uint64 m_ScissorRect			: 48;
	uint32 m_ProgramVariation		: 32;
	uint32 m_StencilTestBack		: 20;			// Test  | (Ref<<4) | (Mask<<12)
	uint32 m_StencilTestFront		: 20;			// Test  | (Ref<<4) | (Mask<<12)
	uint32 m_StencilOpBack			: 16;			// SFail | (ZFail<<4) | (ZPass<<8)
	uint32 m_StencilOpFront			: 16;			// SFail | (ZFail<<4) | (ZPass<<8)
	uint32 m_StencilMask			: 8;
	uint32 m_DepthOffset			: 8;
	uint32 m_VertexAttribUsageMask	: 8;
	uint32 m_Flags					: 8;
	uint32 m_BlendMode				: 4;
	uint32 m_ZTest					: 3;
	uint32 m_FaceCull				: 2;
	uint32 m_RasterMode				: 2;
	uint32 m_bWriteZ				: 1;
	uint32 m_bWriteColor			: 1;
	uint32 m_bStencil				: 1;
};

// ----------------------------------------------------------------
// Class:		FRenderDriverStats
// Description: N/A
// ----------------------------------------------------------------
class FRenderDriverStats
{
public:
	void Reset()
	{
		m_nGeometryCommands = 0;
		m_nTriangles = 0;
	}

	// Number of draw calls
	int32 m_nGeometryCommands;
	// Number of triangles
	int32 m_nTriangles;
};

// ----------------------------------------------------------------
// Class:		FRenderDriver
// Description: Render device abstraction layer
// ----------------------------------------------------------------
class FRenderDriver : public FDeviceDriver
{
	F_CLASS_DECLARE(FRenderDriver, FDeviceDriver);

public:
	// Install driver
	virtual bool Install(int Width, int Height, int Flags, const char* pName) pure;
	// Uninstall driver
	virtual void Uninstall() pure;

	// Loads all programs from the specified path
	virtual void LoadPrograms(const FString& Path) pure;
	// Reloads all loaded programs
	virtual void ReloadPrograms() pure;

	// Submit command buffer
	virtual void Submit(const FRenderCommand* const* ppCommands, int nCommands, int Flags) pure;
	// Page flip at end of frame
	virtual void PageFlip() pure;

	// Returns the value of the specified feature
	virtual int GetFeature(FRenderFeature) pure;
	// Returns the dimensions of the backbuffer
	virtual ivec2 GetBackbufferDimensions() const pure;
	// Returns the backend vendor
	virtual FRenderDeviceVendor GetVendor() const pure;
	// Returns the number of draw calls since the last page flip
	virtual const FRenderDriverStats& GetInfo() const pure;

	// Returns the number of bytes per texel of specific color format
	static int GetFormatBytesPerPixel(FRenderTextureFormat);
};
