// ----------------------------------------------------------------
// File: gpu_pipeline_util.h
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#pragma once

#include <framework/base/hash/hash.h>
#include "gpu_attribute.h"
#include "gpu_geometry.h"

// ----------------------------------------------------------------
// Namespace:	FGpuPipelineUtil
// Description:	Shared helpers for packing pipeline state into comparable keys
// ----------------------------------------------------------------
namespace FGpuPipelineUtil
{
	// ----------------------------------------------------------------
	// Function:	GetAttribKey
	// Description:	Pack all pipeline-affecting render state into bits 0-29 of a uint64
	// ----------------------------------------------------------------
	inline uint64 GetAttribKey(const FGpuAttrib& Attrib)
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

	// ----------------------------------------------------------------
	// Function:	GetGeometryHash
	// Description:	Hash the geometry vertex layout
	// ----------------------------------------------------------------
	inline uint32 GetGeometryHash(const FGpuGeometry& Geometry)
	{
		const uint16 Stride = Geometry.GetStride();
		return FHash32(Geometry.GetVertexAttribs(), sizeof(FGpuGeometry::LVertexAttrib) * F_GPU_MAX_VERTEX_ATTRIBS) ^ FHash32(&Stride, sizeof(Stride));
	}

	// ----------------------------------------------------------------
	// Function:	GetStateKey
	// Description:	Build the full packed pipeline state key from attrib, geometry and opaque target format ints
	// ----------------------------------------------------------------
	inline uint64 GetStateKey(const FGpuAttrib& Attrib, const FGpuGeometry& Geometry, int ColorFormat, int DepthFormat)
	{
		uint64 StateKey = GetAttribKey(Attrib);							// bits 0-29
		StateKey |= uint64(uint8(ColorFormat)) << 30;					// 8 bits
		StateKey |= uint64(uint8(DepthFormat)) << 38;					// 8 bits
		StateKey |= uint64(GetGeometryHash(Geometry) & 0x3FFFFu) << 46;	// 18 bits
		return StateKey;
	}
}
