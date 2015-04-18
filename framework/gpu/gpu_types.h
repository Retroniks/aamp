// ----------------------------------------------------------------
// File: gpu_types.h
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#pragma once

#include <framework/base/base.h>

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
