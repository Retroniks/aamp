// ----------------------------------------------------------------
// File: gpu_types.h
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#pragma once

#include <framework/base/base.h>

// GPU vendor
enum FGpuVendor
{
	F_GPU_VENDOR_AMD,
	F_GPU_VENDOR_INTEL,
	F_GPU_VENDOR_NVIDIA,
	F_GPU_VENDOR_UNKNOWN,
};

// GPU capability
enum FGpuCapability
{
	F_GPU_CAPABILITY_PROGRAM_GEOMETRY,											// Geometry program support
	F_GPU_CAPABILITY_PROGRAM_TESSELLATION,										// Tessellation program support
	F_GPU_CAPABILITY_PROGRAM_COMPUTE,											// Compute program support
	F_GPU_CAPABILITY_ALIGNMENT_INDEXBUFFER,										// All index buffers must be aligned to this value
	F_GPU_CAPABILITY_ALIGNMENT_VERTEXBUFFER,									// All vertex buffers must be aligned to this value
	F_GPU_CAPABILITY_ALIGNMENT_CONSTANTBUFFER,									// All constant buffers must be aligned to this value
	F_GPU_CAPABILITY_HARDWARE_PCF,												// Supports hardware shadow map PCF
};

// Clear flags
enum FGpuClearFlag
{
	F_GPU_CLEAR_COLOR						= F_BIT(0),
	F_GPU_CLEAR_DEPTH						= F_BIT(1),
	F_GPU_CLEAR_STENCIL						= F_BIT(2),
};

// Primitives
enum FGpuPrimitive
{
	F_GPU_PRIMITIVE_LINE_LIST,
	F_GPU_PRIMITIVE_POINT_LIST,
	F_GPU_PRIMITIVE_TRIANGLE_LIST,
	F_GPU_PRIMITIVE_TRIANGLE_STRIP,
};

// Raster modes
enum FGpuRasterMode
{
	F_GPU_RASTERMODE_WIRE,														// Raster primitives as lines
	F_GPU_RASTERMODE_FILL,														// Raster filled primitives
};

// Cull mode
enum FGpuCullMode
{
	F_GPU_CULL_NONE,
	F_GPU_CULL_BACK,
	F_GPU_CULL_FRONT,
};

// Texture types
enum FGpuTextureType
{
	F_GPU_TEXTURE_2D,															// 2D texture
	F_GPU_TEXTURE_3D,															// 3D texture
	F_GPU_TEXTURE_CUBEMAP,														// Cube texture
};

// Misc texture constants
enum FGpuTextureConstants
{
	F_GPU_TEXTURE_BIT_ZFMT					= 0x40,								// Bit to indicate depth format
	F_GPU_TEXTURE_BIT_MIPMAP				= 0x20,								// Bit set if filter has mipmapping
};

// Texture formats
enum FGpuTextureFormat
{
	F_GPU_TEXTURE_FORMAT_R8,													// Integer format
	F_GPU_TEXTURE_FORMAT_RGB8,													// Integer format
	F_GPU_TEXTURE_FORMAT_RGBA8,													// Integer format
	F_GPU_TEXTURE_FORMAT_RGB10_A2,												// Integer format
	F_GPU_TEXTURE_FORMAT_SRGB8,													// Integer format
	F_GPU_TEXTURE_FORMAT_SRGB8_A8,												// Integer format
	F_GPU_TEXTURE_FORMAT_R16F,													// Float format
	F_GPU_TEXTURE_FORMAT_R32F,													// Float format
	F_GPU_TEXTURE_FORMAT_RGB16F,												// Float format
	F_GPU_TEXTURE_FORMAT_RGBA16F,												// Float format
	F_GPU_TEXTURE_FORMAT_R11F_G11F_B10F,										// Float format

	F_GPU_TEXTURE_FORMAT_Z16 = F_GPU_TEXTURE_BIT_ZFMT,							// 16-bit depth
	F_GPU_TEXTURE_FORMAT_Z24,													// 24-bit depth
	F_GPU_TEXTURE_FORMAT_Z32,													// 32-bit depth
	F_GPU_TEXTURE_FORMAT_Z24_S8,												// 24-bit depth + 8-bit stencil
};

// Texture wrap
enum FGpuTextureWrap
{
	F_GPU_TEXTURE_WRAP_REPEAT,													// Repeat texture
	F_GPU_TEXTURE_WRAP_CLAMP,													// Clamp to texture edges
};

// Texture filters
enum FGpuTextureFilter
{
	F_GPU_TEXTURE_FILTER_NEAREST			= 0x01,								// Simple point sampling
	F_GPU_TEXTURE_FILTER_NEAREST_MIPMAP		= 0x02 | F_GPU_TEXTURE_BIT_MIPMAP,	// Simple point sampling with linear mipmap sampling
	F_GPU_TEXTURE_FILTER_BILINEAR			= 0x04,								// Bilinear sampling
	F_GPU_TEXTURE_FILTER_BILINEAR_MIPMAP	= 0x08 | F_GPU_TEXTURE_BIT_MIPMAP,	// Bilinear sampling with linear mipmap sampling
	F_GPU_TEXTURE_FILTER_SHADOW				= 0x10,								// Hardware PCF if available
};

// Texture flags
enum FGpuTextureFlag
{
	F_GPU_TEXTURE_FLAG_SHADOWMAP			= F_BIT(0),							// Texture is shadow map
};

// Tests
enum FGpuTest
{
	F_GPU_TEST_LESS,
	F_GPU_TEST_LESS_EQUAL,
	F_GPU_TEST_EQUAL,
	F_GPU_TEST_NOT_EQUAL,
	F_GPU_TEST_GREATER,
	F_GPU_TEST_GREATER_EQUAL,
	F_GPU_TEST_ALWAYS,
};

// Stencil operations
enum FGpuStencilOperation
{
	F_GPU_STENCILOP_ZERO,
	F_GPU_STENCILOP_KEEP,
	F_GPU_STENCILOP_REPLACE,
	F_GPU_STENCILOP_INCR,
	F_GPU_STENCILOP_DECR,
	F_GPU_STENCILOP_INCR_WRAP,
	F_GPU_STENCILOP_DECR_WRAP,
	F_GPU_STENCILOP_INVERT,
};

// Blend operations
enum FGpuBlendOperation
{
	F_GPU_BLEND_ZERO,
	F_GPU_BLEND_ONE,
	F_GPU_BLEND_SRCCOLOR,
	F_GPU_BLEND_INVSRCCOLOR,
	F_GPU_BLEND_SRCALPHA,
	F_GPU_BLEND_INVSRCALPHA,
	F_GPU_BLEND_DESTCOLOR,
	F_GPU_BLEND_INVDESTCOLOR,
	F_GPU_BLEND_DESTALPHA,
	F_GPU_BLEND_INVDESTALPHA,
};

// Pre-defined blend modes
enum FGpuBlendMode
{
	F_GPU_BLENDMODE_REPLACE,													// sc
	F_GPU_BLENDMODE_ADD,														// sc + dc
	F_GPU_BLENDMODE_SCREEN,														// sc + dc*(1-sc)
	F_GPU_BLENDMODE_MODULATE,													// sc * dc
	F_GPU_BLENDMODE_ALPHAADD,													// sc*sa + dc
	F_GPU_BLENDMODE_ALPHABLEND,													// sc*sa + dc*(1-sa)
	F_GPU_BLENDMODE_ALPHABLEND_PREMULT,											// sc + dc*(1-sa)
};

// Attribute flags
enum FGpuAttributeFlag
{
	F_RENDER_ATTRIBFLAG_CLIPPLANE0			= F_BIT(0),							// Clip plane 0
	F_RENDER_ATTRIBFLAG_CLIPPLANE1			= F_BIT(1),							// Clip plane 1
};

// Vertex attributes
// TODO: These are hardcoded and should probably be replaced with a more dynamic solution
enum FGpuVertexAttrib
{
	F_GPU_VATTRIB_POSITION,														// "VPosition"
	F_GPU_VATTRIB_NORMAL,														// "VNormal"
	F_GPU_VATTRIB_TANGENT,														// "VTangent"
	F_GPU_VATTRIB_TEXCOORD0,													// "VTexCoord0"
	F_GPU_VATTRIB_TEXCOORD1,													// "VTexCoord1"
	F_GPU_VATTRIB_COLOR,														// "VColor"
	F_GPU_MAX_VATTRIB,
};

// Vertex attributes bits. Used for enabling/disabling vertex attributes
enum FGpuVertexAttribBit
{
	F_GPU_VATTRIB_BIT_POSITION				= F_BIT(0),
	F_GPU_VATTRIB_BIT_NORMAL				= F_BIT(1),
	F_GPU_VATTRIB_BIT_TANGENT				= F_BIT(2),
	F_GPU_VATTRIB_BIT_TEXCOORD0				= F_BIT(3),
	F_GPU_VATTRIB_BIT_TEXCOORD1				= F_BIT(4),
	F_GPU_VATTRIB_BIT_COLOR					= F_BIT(5)
};

// Buffer types
enum FGpuBufferType
{
	F_GPU_BUFFER_UNASSIGNED,													// Used for initialization only
	F_GPU_BUFFER_INDEX,															// Index buffer
	F_GPU_BUFFER_VERTEX,														// Vertex buffer
	F_GPU_BUFFER_CONSTANT,														// Program constants
	F_GPU_BUFFER_STORAGE														// Program storage
};

// Data types
enum FGpuDataType
{
	F_GPU_DATATYPE_INT8,
	F_GPU_DATATYPE_INT16,
	F_GPU_DATATYPE_INT32,
	F_GPU_DATATYPE_UINT8,
	F_GPU_DATATYPE_UINT16,
	F_GPU_DATATYPE_UINT32,
	F_GPU_DATATYPE_FLOAT32,
};

// Buffer usage
enum FGpuUsage
{
	F_GPU_USAGE_STATIC,															// Static usage. Fill once render many
	F_GPU_USAGE_DYNAMIC															// Dynamic usage. Fill many render many
};

// How to treat local data (system memory) after uploaded to render device
enum FGpuLocalDataUsage
{
	F_GPU_LOCALDATA_STATIC,														// Data is considered static and available through the entire program
	F_GPU_LOCALDATA_COPY,														// Copy data before using it (scoped heap allocation)
	F_GPU_LOCALDATA_FREE,														// Free data when done (heap allocation without an associated free)
};

// Command buffer flags
enum LGpuCommandBufferFlags
{
	F_GPU_CMDBUFFERFLAG_SORT				= F_BIT(0),							// Sort commands on priority and attributes
};

// Misc constants
enum
{
	F_GPU_MAX_COLORATTACHMENTS				= 8,								// Maximum number of color attachments in a render target
	F_GPU_MAX_TEXTUREBINDINGS				= 8,								// Maximum number of textures in a attrib struct
	F_GPU_MAX_CONSTANTBINDINGS				= 2,								// Maximum number of constant buffers in a attrib struct
};
