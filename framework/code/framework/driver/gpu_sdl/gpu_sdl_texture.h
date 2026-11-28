// ----------------------------------------------------------------
// File: gpu_sdl_texture.h
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#pragma once

#include <SDL3/SDL.h>
#include <framework/graphics/gpu/gpu_texture.h>

class FGpuContext_SDL;

// ----------------------------------------------------------------
// Class:		FGpuTexture_SDL
// Description:	N/A
// ----------------------------------------------------------------
class FGpuTexture_SDL : public FGpuTexture
{
	static constexpr int MAX_PENDING_UPLOADS = F_GPU_MAX_MIP_LEVELS * FMax(int(F_GPU_CUBE_FACE_COUNT), F_GPU_MAX_ARRAY_LAYERS);

	struct LPendingUpload
	{
		SDL_GPUTransferBuffer* m_pTransferBuffer = nullptr;
		int m_MipLevel = 0;
		int m_LayerOrDepthSlice = 0;
		int m_DepthSliceCount = 1;
		int m_X = 0;
		int m_Y = 0;
		int m_Width = 0;	// 0 means full mip width
		int m_Height = 0;	// 0 means full mip height
	};

public:
	FGpuTexture_SDL(FGpuContext_SDL* pContext, const FGpuTextureDesc& Desc);
	virtual ~FGpuTexture_SDL();

	// Enqueue for deletion
	virtual void Release() override final;

	// Stage new pixel data for upload to an existing GPU texture at the specified mip level and layer-or-depth-slice
	void StageUpload(const void* pData, int BytesPerPixel, int MipLevel, int LayerOrDepthSlice, int DepthSliceCount);
	// Stage a sub-region upload. pData points to the top-left pixel and SrcRowPitch is the source row pitch in bytes
	void StageSubUpload(const void* pData, int SrcRowPitch, int BytesPerPixel, int X, int Y, int Width, int Height, int MipLevel, int LayerOrDepthSlice);
	// Issue the texture upload command in a copy pass and release the transfer buffer
	void FlushUpload(SDL_GPUCopyPass* pCopyPass);

	// Returns true if there are staged uploads waiting to be flushed
	bool HasPendingUploads() const { return m_nPendingUploads > 0; }
	// Returns true if the native texture was created
	bool IsValid() const { return m_pSDLTexture != nullptr; }
	// Returns the underlying SDL texture handle
	SDL_GPUTexture* GetSDLTexture() const { return m_pSDLTexture; }
	// Returns the SDL texture format
	SDL_GPUTextureFormat GetSDLFormat() const { return m_SDLFormat; }

	// Resolve queued-resource indirection and return the underlying SDL resource
	static FGpuTexture_SDL* Get(FGpuTexture* pTexture);

private:
	FGpuContext_SDL* m_pContext = nullptr;
	SDL_GPUDevice* m_pSDLDevice = nullptr;
	SDL_GPUTexture* m_pSDLTexture = nullptr;
	SDL_GPUTextureFormat m_SDLFormat = SDL_GPU_TEXTUREFORMAT_INVALID;

	LPendingUpload m_aPendingUploads[MAX_PENDING_UPLOADS];
	int m_nPendingUploads = 0;
};
