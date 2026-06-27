// ----------------------------------------------------------------
// File: gpu_sdl_fence.cpp
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#include "gpu_sdl_fence.h"

// ----------------------------------------------------------------
// Function:	FGpuFence_SDL
// Description:	N/A
// ----------------------------------------------------------------
FGpuFence_SDL::FGpuFence_SDL(SDL_GPUDevice* pDevice, SDL_GPUFence* pFence) : m_pSDLDevice(pDevice), m_pSDLFence(pFence)
{
}

// ----------------------------------------------------------------
// Function:	~FGpuFence_SDL
// Description:	N/A
// ----------------------------------------------------------------
FGpuFence_SDL::~FGpuFence_SDL()
{
	Destroy();
}

// ----------------------------------------------------------------
// Function:	Query
// Description:	Returns true if the GPU has signalled the fence
// ----------------------------------------------------------------
bool FGpuFence_SDL::Query() const
{
	if (m_pSDLFence)
		return SDL_QueryGPUFence(m_pSDLDevice, m_pSDLFence);

	return true;
}

// ----------------------------------------------------------------
// Function:	Wait
// Description:	Block until the GPU signals the fence
// ----------------------------------------------------------------
void FGpuFence_SDL::Wait()
{
	if (m_pSDLFence)
		SDL_WaitForGPUFences(m_pSDLDevice, true, &m_pSDLFence, 1);
}

// ----------------------------------------------------------------
// Function:	Destroy
// Description:	Release the SDL fence resource
// ----------------------------------------------------------------
void FGpuFence_SDL::Destroy()
{
	if (m_pSDLFence)
	{
		SDL_ReleaseGPUFence(m_pSDLDevice, m_pSDLFence);
		m_pSDLFence = nullptr;
	}
}
