// ----------------------------------------------------------------
// File: gpu_pipeline.h
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#pragma once

#include <framework/base/hash/stringhash.h>
#include "gpu_geometry.h"

class FReader;
class FWriter;
class FGpuAttrib;

// ----------------------------------------------------------------
// Struct:		FGpuPipelineDesc
// Description:	All relevant fields needed to build or identify a graphics pipeline
// ----------------------------------------------------------------
struct FGpuPipelineDesc
{
	FGpuPipelineDesc() = default;
	FGpuPipelineDesc(const FGpuAttrib& Attrib, const FGpuGeometry& Geometry, int ColorFormat, int DepthFormat);

	// Deserialize
	friend FReader& operator >> (FReader&, FGpuPipelineDesc&);
	// Serialize
	friend FWriter& operator << (FWriter&, const FGpuPipelineDesc&);

	// Attrib
	FStringHash m_Shader;
	uint32 m_StencilOpFront;
	uint32 m_StencilOpBack;
	uint32 m_StencilTestFront;
	uint32 m_StencilTestBack;
	uint8 m_ShaderCombination;
	uint8 m_BlendMode;
	uint8 m_ZTest;
	uint8 m_FaceCull;
	uint8 m_RasterMode;
	uint8 m_StencilMask;
	bool m_bWriteZ;
	bool m_bWriteColor;
	bool m_bStencil;

	// Geometry
	FGpuGeometry::LVertexAttrib m_VertexAttribs[F_GPU_MAX_VERTEX_ATTRIBS];
	FGpuPrimitive m_Primitive;
	uint16 m_Stride;

	// Target formats
	int m_ColorFormat;
	int m_DepthFormat;
};

// ----------------------------------------------------------------
// Struct:		FGpuPipelineKey
// Description:	Pipeline cache key
// ----------------------------------------------------------------
class FGpuPipelineKey
{
public:
	explicit FGpuPipelineKey(const FGpuPipelineDesc& Desc);
	~FGpuPipelineKey() = default;

	// Default equality operator
	bool operator == (const FGpuPipelineKey& o) const = default;
	// Default inequality operator
	bool operator != (const FGpuPipelineKey& o) const = default;
	// Less-than operator for sorting
	bool operator < (const FGpuPipelineKey& o) const;

private:
	uint64 m_ShaderKey;
	uint64 m_StateKey;
};

// ----------------------------------------------------------------
// Function:	operator <
// Description:	N/A
// ----------------------------------------------------------------
inline bool FGpuPipelineKey::operator < (const FGpuPipelineKey& o) const
{
	if (m_ShaderKey != o.m_ShaderKey)
		return m_ShaderKey < o.m_ShaderKey;
	else
		return m_StateKey < o.m_StateKey;
}
