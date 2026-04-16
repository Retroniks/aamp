// ----------------------------------------------------------------
// File: gpu_sdl_pipeline.h
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#pragma once

#include <SDL3/SDL.h>
#include <framework/base/container/flatmap.h>
#include <framework/graphics/gpu/gpu_shader.h>
#include <framework/graphics/gpu/gpu_attribute.h>
#include <framework/graphics/gpu/gpu_geometry.h>
#include "gpu_sdl_shaderregistry.h"

// ----------------------------------------------------------------
// Struct:		FGpuPipelineKey
// Description:	Pipeline cache key
// ----------------------------------------------------------------
struct FGpuPipelineKey
{
	// Construct a pipeline key from render state, geometry layout and opaque target format ints
	FGpuPipelineKey(const FGpuAttrib* pAttrib, const FGpuGeometry* pGeometry, int ColorFormat, int DepthFormat);
	// Default destructor
	~FGpuPipelineKey() = default;

	// Default equality operator
	bool operator == (const FGpuPipelineKey& o) const = default;
	// Default inequality operator
	bool operator != (const FGpuPipelineKey& o) const = default;
	// Less-than operator for sorting
	bool operator < (const FGpuPipelineKey& o) const
	{
		if (m_ShaderKey != o.m_ShaderKey)
			return m_ShaderKey < o.m_ShaderKey;
		else
			return m_StateKey < o.m_StateKey;
	}

	uint64 m_ShaderKey;
	uint64 m_StateKey;
};

// ----------------------------------------------------------------
// Class:		FGpuPipelineCache_SDL
// Description:	Graphics pipeline cache
// ----------------------------------------------------------------
class FGpuPipelineCache_SDL
{
public:
	FGpuPipelineCache_SDL() = default;
	~FGpuPipelineCache_SDL();

	// Create graphics pipeline cache
	void Create(SDL_GPUDevice* pDevice);
	// Destroy graphics pipeline cache
	void Destroy();

	// Get or create a graphics pipeline matching the specified render state, geometry layout and target formats
	SDL_GPUGraphicsPipeline* GetOrCreate(const FGpuAttrib* pAttrib, const FGpuGeometry* pGeometry, const FGpuShader_SDL* pShader, SDL_GPUTextureFormat ColorFormat, SDL_GPUTextureFormat DepthFormat);

private:
	SDL_GPUGraphicsPipeline* BuildPipeline(const FGpuAttrib* pAttrib, const FGpuGeometry* pGeometry, const FGpuShader_SDL* pShader, SDL_GPUTextureFormat ColorFormat, SDL_GPUTextureFormat DepthFormat);

	SDL_GPUDevice* m_pSDLDevice = nullptr;
	FFlatMap<FGpuPipelineKey, SDL_GPUGraphicsPipeline*> m_Pipelines;
};

// ----------------------------------------------------------------
// Class:		FGpuComputePipelineCache_SDL
// Description:	Compute pipeline cache
// ----------------------------------------------------------------
class FGpuComputePipelineCache_SDL
{
public:
	FGpuComputePipelineCache_SDL() = default;
	~FGpuComputePipelineCache_SDL();

	// Create compute pipeline cache
	void Create(SDL_GPUDevice* pDevice);
	// Destroy compute pipeline cache
	void Destroy();

	// Get or create a compute pipeline matching the specified shader
	SDL_GPUComputePipeline* GetOrCreate(uint32 NameHash, uint32 Combination, const FGpuShaderRegistry_SDL& Registry);

private:
	SDL_GPUDevice* m_pSDLDevice = nullptr;
	FFlatMap<uint64, SDL_GPUComputePipeline*> m_Pipelines;
};
