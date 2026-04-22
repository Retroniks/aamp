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
// Function:	GetAttribKey
// Description:	Pack all pipeline-affecting render state into bits 0-29 of a uint64
// ----------------------------------------------------------------
uint64 FGpuPipelineUtil::GetAttribKey(const FGpuAttrib& Attrib)
{
	uint64 Key = 0;
	Key |= uint64(Attrib.m_BlendMode)				<< 0;	// 4 bits
	Key |= uint64(Attrib.m_ZTest)					<< 4;	// 3 bits
	Key |= uint64(Attrib.m_bWriteZ)					<< 7;	// 1 bit
	Key |= uint64(Attrib.m_bWriteColor)				<< 8;	// 1 bit
	Key |= uint64(Attrib.m_FaceCull)				<< 9;	// 2 bits
	Key |= uint64(Attrib.m_RasterMode)				<< 11;	// 2 bits
	Key |= uint64(Attrib.m_bStencil)				<< 13;	// 1 bit
	Key |= uint64(Attrib.m_StencilOpFront & 0xFF)	<< 14;	// 8 bits
	Key |= uint64(Attrib.m_StencilOpBack & 0xFF)	<< 22;	// 8 bits
	return Key;
}

uint64 FGpuPipelineUtil::GetAttribKey(const FGpuPipelineDesc& Desc)
{
	uint64 Key = 0;
	Key |= uint64(Desc.m_BlendMode)					<< 0;	// 4 bits
	Key |= uint64(Desc.m_ZTest)						<< 4;	// 3 bits
	Key |= uint64(Desc.m_bWriteZ)					<< 7;	// 1 bit
	Key |= uint64(Desc.m_bWriteColor)				<< 8;	// 1 bit
	Key |= uint64(Desc.m_FaceCull)					<< 9;	// 2 bits
	Key |= uint64(Desc.m_RasterMode)				<< 11;	// 2 bits
	Key |= uint64(Desc.m_bStencil)					<< 13;	// 1 bit
	Key |= uint64(Desc.m_StencilOpFront & 0xFF)		<< 14;	// 8 bits
	Key |= uint64(Desc.m_StencilOpBack  & 0xFF)		<< 22;	// 8 bits
	return Key;
}

// ----------------------------------------------------------------
// Function:	GetGeometryHash
// Description:	Hash the geometry vertex layout
// ----------------------------------------------------------------
uint32 FGpuPipelineUtil::GetGeometryHash(const FGpuGeometry& Geometry)
{
	const uint16 Stride = Geometry.GetStride();
	return FHash32(Geometry.GetVertexAttribs(), sizeof(FGpuGeometry::LVertexAttrib) * F_GPU_MAX_VERTEX_ATTRIBS) ^ FHash32(&Stride, sizeof(Stride));
}

uint32 FGpuPipelineUtil::GetGeometryHash(const FGpuPipelineDesc& Desc)
{
	const uint16 Stride = Desc.m_Stride;
	return FHash32(Desc.m_VertexAttribs, sizeof(FGpuGeometry::LVertexAttrib) * F_GPU_MAX_VERTEX_ATTRIBS) ^ FHash32(&Stride, sizeof(Stride));
}

// ----------------------------------------------------------------
// Function:	GetStateKey
// Description:	Build the full packed pipeline state key from attrib, geometry and opaque target format ints
// ----------------------------------------------------------------
uint64 FGpuPipelineUtil::GetStateKey(const FGpuPipelineDesc& Desc)
{
	uint64 StateKey = GetAttribKey(Desc);							// bits 0-29
	StateKey |= uint64(uint8(Desc.m_ColorFormat)) << 30;			// 8 bits
	StateKey |= uint64(uint8(Desc.m_DepthFormat)) << 38;			// 8 bits
	StateKey |= uint64(GetGeometryHash(Desc) & 0x3FFFFu) << 46;		// 18 bits
	return StateKey;
}
