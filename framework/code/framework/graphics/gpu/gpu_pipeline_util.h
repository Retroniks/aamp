// ----------------------------------------------------------------
// File: gpu_pipeline_util.h
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#pragma once

#include <framework/base/hash/hash.h>

class FGpuGraphicsAttrib;
class FGpuGeometry;
struct FGpuPipelineDesc;

// ----------------------------------------------------------------
// Namespace:	FGpuPipelineUtil
// Description:	Shared helpers for packing pipeline state into comparable keys
// ----------------------------------------------------------------
namespace FGpuPipelineUtil
{
	// Pack render state into bits 0-29 of a uint32 (blend, ZTest, ZWrite, cull, raster, stencil op)
	uint32 GetStateKey(const FGpuGraphicsAttrib& Attrib);
	// Pack render state into bits 0-29 of a uint32 (blend, ZTest, ZWrite, cull, raster, stencil op)
	uint32 GetStateKey(const FGpuPipelineDesc& Desc);
	// Pack the stencil pipeline state into a uint32
	uint32 GetStencilKey(const FGpuGraphicsAttrib& Attrib);
	// Pack the stencil pipeline state into a uint32
	uint32 GetStencilKey(const FGpuPipelineDesc& Desc);
	// Hash the geometry vertex layout and primitive
	uint32 GetGeometryHash(const FGpuGeometry& Geometry);
	// Hash the geometry vertex layout and primitive
	uint32 GetGeometryHash(const FGpuPipelineDesc& Desc);
	// Hash the color attachment formats and depth format
	uint32 GetFormatKey(const FGpuPipelineDesc& Desc);
}
