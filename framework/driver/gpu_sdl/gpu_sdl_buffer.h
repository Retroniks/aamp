// ----------------------------------------------------------------
// File: gpu_sdl_buffer.h
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#pragma once

#include <SDL3/SDL.h>
#include <framework/graphics/gpu/gpu_buffer.h>

class FGpuContext_SDL;

// ----------------------------------------------------------------
// Class:		FGpuBuffer_SDL
// Description:	N/A
// ----------------------------------------------------------------
class FGpuBuffer_SDL : public FGpuBuffer
{
public:
	FGpuBuffer_SDL(FGpuContext_SDL* pContext, const FGpuBufferDesc& Desc);
	virtual ~FGpuBuffer_SDL();

	// Enqueue for deletion
	virtual void Release() override final;

	// Returns the underlying SDL buffer handle
	SDL_GPUBuffer* GetSDLBuffer() const { return m_pSDLBuffer; }

	// Resolve reference-buffer indirection and return the underlying SDL resource
	static FGpuBuffer_SDL* Get(FGpuBuffer* pBuffer, size_t& rByteOffset);
	// Resolve reference-buffer indirection and return the underlying SDL resource
	static FGpuBuffer_SDL* Get(FGpuBuffer* pBuffer);

private:
	SDL_GPUDevice* m_pSDLDevice = nullptr;
	SDL_GPUBuffer* m_pSDLBuffer = nullptr;
	FGpuContext_SDL* m_pContext;
};

// ----------------------------------------------------------------
// Class:		FGpuTransferBuffer_SDL
// Description:	N/A
// ----------------------------------------------------------------
class FGpuTransferBuffer_SDL : public FGpuTransferBuffer
{
public:
	FGpuTransferBuffer_SDL(FGpuContext_SDL* pContext, const FGpuTransferBufferDesc& Desc);
	virtual ~FGpuTransferBuffer_SDL();

	// Enqueue for deletion
	virtual void Release() override final;
	// Map transfer buffer to CPU accessible memory
	virtual void* Map(bool bCycle) override final;
	// Unmap transfer buffer from CPU accessible memory
	virtual void Unmap() override final;

	// Returns the underlying SDL transfer buffer handle
	SDL_GPUTransferBuffer* GetSDLTransferBuffer() const { return m_pSDLTransferBuffer; }

private:
	SDL_GPUDevice* m_pSDLDevice = nullptr;
	SDL_GPUTransferBuffer* m_pSDLTransferBuffer = nullptr;
	FGpuContext_SDL* m_pContext;
};
