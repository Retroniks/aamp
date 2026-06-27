// ----------------------------------------------------------------
// File: gpu_sdl_sampler.h
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#pragma once

#include <SDL3/SDL.h>
#include <framework/graphics/gpu/gpu_sampler.h>

class FGpuContext_SDL;

// ----------------------------------------------------------------
// Class:		FGpuSampler_SDL
// Description:	SDL GPU sampler object
// ----------------------------------------------------------------
class FGpuSampler_SDL : public FGpuSampler
{
public:
	FGpuSampler_SDL(FGpuContext_SDL* pContext, const FGpuSamplerDesc& Desc);
	virtual ~FGpuSampler_SDL();

	// Returns the underlying SDL sampler handle
	SDL_GPUSampler* GetSDLSampler() const { return m_pSDLSampler; }

private:
	SDL_GPUDevice* m_pSDLDevice = nullptr;
	SDL_GPUSampler* m_pSDLSampler = nullptr;
};
