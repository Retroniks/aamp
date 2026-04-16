// ----------------------------------------------------------------
// File: gpu_sdl_buffer.cpp
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#include "gpu_sdl_context.h"
#include "gpu_sdl_buffer.h"

// ----------------------------------------------------------------
// Function:	FGpuBuffer_SDL
// Description:	N/A
// ----------------------------------------------------------------
FGpuBuffer_SDL::FGpuBuffer_SDL(FGpuContext_SDL* pContext, const FGpuBufferDesc& Desc)
	: m_pSDLDevice(pContext->GetSDLDevice())
	, m_pContext(pContext)
{
	m_Usage = Desc.m_Usage;
	m_Hint = Desc.m_Hint;
	m_Size = Desc.m_Size;

	SDL_GPUBufferCreateInfo CreateInfo{};
	CreateInfo.size = FTruncateCast<uint32>(Desc.m_Size);

	uint32 SDLUsage = 0;
	if (Desc.m_Usage & F_GPU_BUFFER_USAGE_VERTEX)
		SDLUsage |= SDL_GPU_BUFFERUSAGE_VERTEX;
	if (Desc.m_Usage & F_GPU_BUFFER_USAGE_INDEX)
		SDLUsage |= SDL_GPU_BUFFERUSAGE_INDEX;
	if (Desc.m_Usage & F_GPU_BUFFER_USAGE_INDIRECT)
		SDLUsage |= SDL_GPU_BUFFERUSAGE_INDIRECT;
	if (Desc.m_Usage & F_GPU_BUFFER_USAGE_STORAGE_READ)
		SDLUsage |= SDL_GPU_BUFFERUSAGE_GRAPHICS_STORAGE_READ | SDL_GPU_BUFFERUSAGE_COMPUTE_STORAGE_READ;
	if (Desc.m_Usage & F_GPU_BUFFER_USAGE_STORAGE_WRITE)
		SDLUsage |= SDL_GPU_BUFFERUSAGE_COMPUTE_STORAGE_WRITE;
	F_ASSERT_MSG(SDLUsage != 0, "Buffer created with no usage flags");
	CreateInfo.usage = SDLUsage;

	m_pSDLBuffer = SDL_CreateGPUBuffer(m_pSDLDevice, &CreateInfo);
}

// ----------------------------------------------------------------
// Function:	~FGpuBuffer_SDL
// Description:	N/A
// ----------------------------------------------------------------
FGpuBuffer_SDL::~FGpuBuffer_SDL()
{
	if (m_pSDLBuffer)
	{
		SDL_ReleaseGPUBuffer(m_pSDLDevice, m_pSDLBuffer);
		m_pSDLBuffer = nullptr;
	}
	m_Size = 0;
}

// ----------------------------------------------------------------
// Function:	Release
// Description:	N/A
// ----------------------------------------------------------------
void FGpuBuffer_SDL::Release()
{
	m_pContext->Delete(this);
}

// ----------------------------------------------------------------
// Function:	Get
// Description:	N/A
// ----------------------------------------------------------------
FGpuBuffer_SDL* FGpuBuffer_SDL::Get(FGpuBuffer* pBuffer, size_t& rByteOffset)
{
	FGpuBuffer* pResolved = ResolveBuffer(pBuffer, rByteOffset);
	return static_cast<FGpuBuffer_SDL*>(pResolved);
}

// ----------------------------------------------------------------
// Function:	Get
// Description:	N/A
// ----------------------------------------------------------------
FGpuBuffer_SDL* FGpuBuffer_SDL::Get(FGpuBuffer* pBuffer)
{
	size_t ByteOffset = 0;
	return Get(pBuffer, ByteOffset);
}

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

// ----------------------------------------------------------------
// Function:	FGpuTransferBuffer_SDL
// Description:	N/A
// ----------------------------------------------------------------
FGpuTransferBuffer_SDL::FGpuTransferBuffer_SDL(FGpuContext_SDL* pContext, const FGpuTransferBufferDesc& Desc)
	: m_pSDLDevice(pContext->GetSDLDevice())
	, m_pContext(pContext)
{
	m_Usage = Desc.m_Usage;
	m_Size = Desc.m_Size;

	SDL_GPUTransferBufferCreateInfo CreateInfo{};
	CreateInfo.size = FTruncateCast<uint32>(Desc.m_Size);
	CreateInfo.usage = (Desc.m_Usage == FGpuTransferBufferUsage::UPLOAD)
		? SDL_GPU_TRANSFERBUFFERUSAGE_UPLOAD
		: SDL_GPU_TRANSFERBUFFERUSAGE_DOWNLOAD;

	m_pSDLTransferBuffer = SDL_CreateGPUTransferBuffer(m_pSDLDevice, &CreateInfo);
}

// ----------------------------------------------------------------
// Function:	~FGpuTransferBuffer_SDL
// Description:	N/A
// ----------------------------------------------------------------
FGpuTransferBuffer_SDL::~FGpuTransferBuffer_SDL()
{
	if (m_pSDLTransferBuffer)
	{
		SDL_ReleaseGPUTransferBuffer(m_pSDLDevice, m_pSDLTransferBuffer);
		m_pSDLTransferBuffer = nullptr;
	}
	m_Size = 0;
}

// ----------------------------------------------------------------
// Function:	Release
// Description:	N/A
// ----------------------------------------------------------------
void FGpuTransferBuffer_SDL::Release()
{
	m_pContext->Delete(this);
}

// ----------------------------------------------------------------
// Function:	Map
// Description:	N/A
// ----------------------------------------------------------------
void* FGpuTransferBuffer_SDL::Map(bool bCycle)
{
	return SDL_MapGPUTransferBuffer(m_pSDLDevice, m_pSDLTransferBuffer, bCycle);
}

// ----------------------------------------------------------------
// Function:	Unmap
// Description:	N/A
// ----------------------------------------------------------------
void FGpuTransferBuffer_SDL::Unmap()
{
	SDL_UnmapGPUTransferBuffer(m_pSDLDevice, m_pSDLTransferBuffer);
}
