// ----------------------------------------------------------------
// File: gpu_sdl_fence.h
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#pragma once

#include <SDL3/SDL.h>
#include <framework/graphics/gpu/gpu_fence.h>

// ----------------------------------------------------------------
// Class:		FGpuFence_SDL
// Description:	N/A
// ----------------------------------------------------------------
class FGpuFence_SDL : public FGpuFence
{
public:
	FGpuFence_SDL(SDL_GPUDevice* pDevice, SDL_GPUFence* pFence);
	~FGpuFence_SDL();

	// Returns true if the GPU has signalled this fence (work is complete)
	virtual bool Query() const override final;
	// Block the calling thread until the GPU signals this fence
	virtual void Wait() override final;
	// Release the fence resource
	virtual void Destroy() override final;

private:
	SDL_GPUDevice* m_pSDLDevice;
	SDL_GPUFence* m_pSDLFence;
};
