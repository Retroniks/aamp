// ----------------------------------------------------------------
// File: gpu_pipeline_util.h
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#pragma once

#include <framework/base/hash/hash.h>

class FGpuAttrib;
class FGpuGeometry;
struct FGpuPipelineDesc;

// ----------------------------------------------------------------
// Namespace:	FGpuPipelineUtil
// Description:	Shared helpers for packing pipeline state into comparable keys
// ----------------------------------------------------------------
namespace FGpuPipelineUtil
{
	// Pack all pipeline-affecting render state into bits 0-29 of a uint64
	uint64 GetAttribKey(const FGpuAttrib& Attrib);
	uint64 GetAttribKey(const FGpuPipelineDesc& Desc);
	// Hash the geometry vertex layout
	uint32 GetGeometryHash(const FGpuGeometry& Geometry);
	uint32 GetGeometryHash(const FGpuPipelineDesc& Desc);
	// Build the full packed pipeline state key from attrib, geometry and opaque target format ints
	uint64 GetStateKey(const FGpuAttrib& Attrib, const FGpuGeometry& Geometry, int ColorFormat, int DepthFormat);
	uint64 GetStateKey(const FGpuPipelineDesc& Desc);
}
