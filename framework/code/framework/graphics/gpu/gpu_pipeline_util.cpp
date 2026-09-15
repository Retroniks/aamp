// ----------------------------------------------------------------
// File: gpu_pipeline_util.cpp
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#include <framework/base/hash/hash.h>
#include "gpu_attribute.h"
#include "gpu_geometry.h"
#include "gpu_pipeline.h"
#include "gpu_pipeline_util.h"

// ----------------------------------------------------------------
// Function:	GetStateKey
// Description:	Pack render state into bits 0-29 of a uint32
// ----------------------------------------------------------------
uint32 FGpuPipelineUtil::GetStateKey(const FGpuGraphicsAttrib& Attrib)
{
	uint32 Key = 0;
	Key |= uint32(Attrib.m_BlendMode) << 0;					// 4 bits
	Key |= uint32(Attrib.m_ZTest) << 4;						// 3 bits
	Key |= uint32(Attrib.m_bWriteZ) << 7;					// 1 bit
	Key |= uint32(Attrib.m_bWriteColor) << 8;				// 1 bit
	Key |= uint32(Attrib.m_FaceCull) << 9;					// 2 bits
	Key |= uint32(Attrib.m_RasterMode) << 11;				// 2 bits
	Key |= uint32(Attrib.m_bStencil) << 13;					// 1 bit
	Key |= uint32(Attrib.m_StencilOpFront & 0xFF) << 14;	// 8 bits
	Key |= uint32(Attrib.m_StencilOpBack & 0xFF) << 22;		// 8 bits
	return Key;
}

// ----------------------------------------------------------------
// Function:	GetStateKey
// Description:	Pack render state into bits 0-29 of a uint32
// ----------------------------------------------------------------
uint32 FGpuPipelineUtil::GetStateKey(const FGpuPipelineDesc& Desc)
{
	uint32 Key = 0;
	Key |= uint32(Desc.m_BlendMode) << 0;					// 4 bits
	Key |= uint32(Desc.m_ZTest) << 4;						// 3 bits
	Key |= uint32(Desc.m_bWriteZ) << 7;						// 1 bit
	Key |= uint32(Desc.m_bWriteColor) << 8;					// 1 bit
	Key |= uint32(Desc.m_FaceCull) << 9;					// 2 bits
	Key |= uint32(Desc.m_RasterMode) << 11;					// 2 bits
	Key |= uint32(Desc.m_bStencil) << 13;					// 1 bit
	Key |= uint32(Desc.m_StencilOpFront & 0xFF) << 14;		// 8 bits
	Key |= uint32(Desc.m_StencilOpBack & 0xFF) << 22;		// 8 bits
	return Key;
}

// ----------------------------------------------------------------
// Function:	GetStencilKey
// Description:	Pack the stencil pipeline state into a uint32
// ----------------------------------------------------------------
uint32 FGpuPipelineUtil::GetStencilKey(const FGpuGraphicsAttrib& Attrib)
{
	if (!Attrib.m_bStencil)
		return 0;

	uint32 Key = 0;
	Key |= uint32((Attrib.m_StencilOpFront >> 8) & 0xFu) << 0;		// 4 bits
	Key |= uint32((Attrib.m_StencilOpBack >> 8) & 0xFu) << 4;		// 4 bits
	Key |= uint32(Attrib.m_StencilTestFront & 0xFu) << 8;			// 4 bits
	Key |= uint32((Attrib.m_StencilTestFront >> 12) & 0xFFu) << 12;	// 8 bits
	Key |= uint32(Attrib.m_StencilTestBack & 0xFu) << 20;			// 4 bits
	Key |= uint32(Attrib.m_StencilMask) << 24;						// 8 bits
	return Key;
}

// ----------------------------------------------------------------
// Function:	GetStencilKey
// Description:	Pack the stencil pipeline state into a uint32
// ----------------------------------------------------------------
uint32 FGpuPipelineUtil::GetStencilKey(const FGpuPipelineDesc& Desc)
{
	if (!Desc.m_bStencil)
		return 0;

	uint32 Key = 0;
	Key |= uint32((Desc.m_StencilOpFront >> 8) & 0xFu) << 0;		// 4 bits
	Key |= uint32((Desc.m_StencilOpBack >> 8) & 0xFu) << 4;			// 4 bits
	Key |= uint32(Desc.m_StencilTestFront & 0xFu) << 8;				// 4 bits
	Key |= uint32((Desc.m_StencilTestFront >> 12) & 0xFFu) << 12;	// 8 bits
	Key |= uint32(Desc.m_StencilTestBack & 0xFu) << 20;				// 4 bits
	Key |= uint32(Desc.m_StencilMask) << 24;						// 8 bits
	return Key;
}

// ----------------------------------------------------------------
// Function:	GetGeometryHash
// Description:	Hash the geometry vertex layout and primitive
// ----------------------------------------------------------------
uint32 FGpuPipelineUtil::GetGeometryHash(const FGpuGeometry& Geometry)
{
	const uint16 Stride = Geometry.GetStride();
	const uint8 Primitive = uint8(Geometry.GetPrimitive());
	return FHash32(Geometry.GetVertexAttribs(), sizeof(FGpuGeometry::LVertexAttrib) * F_GPU_MAX_VERTEX_ATTRIBS) ^ FHash32(&Stride, sizeof(Stride)) ^ FHash32(&Primitive, sizeof(Primitive));
}

// ----------------------------------------------------------------
// Function:	GetGeometryHash
// Description:	Hash the geometry vertex layout and primitive
// ----------------------------------------------------------------
uint32 FGpuPipelineUtil::GetGeometryHash(const FGpuPipelineDesc& Desc)
{
	const uint16 Stride = Desc.m_Stride;
	const uint8 Primitive = uint8(Desc.m_Primitive);
	return FHash32(Desc.m_VertexAttribs, sizeof(FGpuGeometry::LVertexAttrib) * F_GPU_MAX_VERTEX_ATTRIBS) ^ FHash32(&Stride, sizeof(Stride)) ^ FHash32(&Primitive, sizeof(Primitive));
}

// ----------------------------------------------------------------
// Function:	GetFormatKey
// Description:	Hash the color attachment formats and depth format into a uint32
// ----------------------------------------------------------------
uint32 FGpuPipelineUtil::GetFormatKey(const FGpuPipelineDesc& Desc)
{
	return FHash32(Desc.m_aColorFormats, sizeof(Desc.m_aColorFormats)) ^ FHash32(&Desc.m_nColorAttachments, sizeof(Desc.m_nColorAttachments)) ^ FHash32(&Desc.m_DepthFormat, sizeof(Desc.m_DepthFormat));
}
