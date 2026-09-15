// ----------------------------------------------------------------
// File: gpu_sdl_pipeline.h
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#pragma once

#include <SDL3/SDL.h>
#include <framework/base/container/flatmap.h>
#include <framework/graphics/gpu/gpu_pipeline.h>
#include <framework/graphics/gpu/gpu_shader.h>
#include "gpu_sdl_shaderregistry.h"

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
	// Release the cached pipelines but keep the device, so pipelines can be rebuilt afterwards
	void ClearPipelines();

	// Get or create a graphics pipeline matching the specified render state, geometry layout and target formats
	SDL_GPUGraphicsPipeline* GetOrCreate(const FGpuGraphicsAttrib* pAttrib, const FGpuGeometry* pGeometry, const FGpuShader_SDL* pShader, const SDL_GPUTextureFormat* pColorFormats, int nColorFormats, SDL_GPUTextureFormat DepthFormat);
	// Get or create a graphics pipeline from a pipeline descriptor (used for precompilation)
	SDL_GPUGraphicsPipeline* GetOrCreate(const FGpuPipelineDesc& Desc, const FGpuShader_SDL* pShader);

private:
	SDL_GPUGraphicsPipeline* BuildPipeline(const FGpuPipelineDesc& Desc, const FGpuShader_SDL* pShader);

private:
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
	// Release the cached pipelines but keep the device, so pipelines can be rebuilt afterwards
	void ClearPipelines();

	// Get or create a compute pipeline matching the specified shader
	SDL_GPUComputePipeline* GetOrCreate(uint32 NameHash, uint32 Combination, const FGpuShaderRegistry_SDL& Registry);

private:
	SDL_GPUDevice* m_pSDLDevice = nullptr;
	FFlatMap<uint64, SDL_GPUComputePipeline*> m_Pipelines;
};
