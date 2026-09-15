// ----------------------------------------------------------------
// File: gpu_sdl_texture.cpp
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#include "gpu_sdl_context.h"
#include "gpu_sdl_texture.h"
#include "gpu_sdl_translation.h"

// ----------------------------------------------------------------
// Function:	FGpuTexture_SDL
// Description:	N/A
// ----------------------------------------------------------------
FGpuTexture_SDL::FGpuTexture_SDL(FGpuContext_SDL* pContext, const FGpuTextureDesc& Desc)
	: FGpuTexture(Desc)
	, m_pContext(pContext)
	, m_pSDLDevice(pContext->GetSDLDevice())
	, m_SDLFormat(FGpuTranslation_SDL::ToTextureInternalFormat(Desc.m_Format))
{
	const int Depth = m_Type == F_GPU_TEXTURE_3D ? int(m_Depth) : 1;
	const int nMipLevels = HasMipmaps() ? GetNumMipLevels(m_Width, m_Height, Depth) : 1;

	// Usage flags
	SDL_GPUTextureUsageFlags Usage = 0;
	if (IsDepthTexture())
	{
		Usage |= SDL_GPU_TEXTUREUSAGE_DEPTH_STENCIL_TARGET;
		if (Desc.m_Flags & F_GPU_TEXTURE_FLAG_SHADOWMAP)
			Usage |= SDL_GPU_TEXTUREUSAGE_SAMPLER;
	}
	else
	{
		Usage |= SDL_GPU_TEXTUREUSAGE_SAMPLER | SDL_GPU_TEXTUREUSAGE_COLOR_TARGET;
		if (IsStorageRW())
			Usage |= SDL_GPU_TEXTUREUSAGE_COMPUTE_STORAGE_SIMULTANEOUS_READ_WRITE;
	}

	if (!SDL_GPUTextureSupportsFormat(m_pSDLDevice, m_SDLFormat, FGpuTranslation_SDL::ToTextureType(m_Type), Usage))
	{
		FLog::Error("[SDLGpuDrv] Texture format does not support the requested usage");
		return;
	}

	// Set D3D12 optimized hardcoded clear values - these are hints for the fast clear path
	const SDL_PropertiesID Props = SDL_CreateProperties();
	if (!IsDepthTexture() && (Usage & SDL_GPU_TEXTUREUSAGE_COLOR_TARGET))
	{
		SDL_SetFloatProperty(Props, SDL_PROP_GPU_TEXTURE_CREATE_D3D12_CLEAR_R_FLOAT, 0.0f);
		SDL_SetFloatProperty(Props, SDL_PROP_GPU_TEXTURE_CREATE_D3D12_CLEAR_G_FLOAT, 0.0f);
		SDL_SetFloatProperty(Props, SDL_PROP_GPU_TEXTURE_CREATE_D3D12_CLEAR_B_FLOAT, 0.0f);
		SDL_SetFloatProperty(Props, SDL_PROP_GPU_TEXTURE_CREATE_D3D12_CLEAR_A_FLOAT, 1.0f);
	}
	else if (IsDepthTexture())
	{
		SDL_SetFloatProperty(Props, SDL_PROP_GPU_TEXTURE_CREATE_D3D12_CLEAR_DEPTH_FLOAT, 1.0f);
	}

	// Create GPU texture
	SDL_GPUTextureCreateInfo TextureInfo{};
	TextureInfo.props = Props;
	TextureInfo.type = FGpuTranslation_SDL::ToTextureType(m_Type);
	TextureInfo.format = m_SDLFormat;
	TextureInfo.usage = Usage;
	TextureInfo.width = m_Width;
	TextureInfo.height = m_Height;
	TextureInfo.num_levels = nMipLevels;
	TextureInfo.sample_count = SDL_GPU_SAMPLECOUNT_1;

	if (m_Type == F_GPU_TEXTURE_CUBE)
		TextureInfo.layer_count_or_depth = F_GPU_CUBE_FACE_COUNT;
	else if (m_Type == F_GPU_TEXTURE_3D)
		TextureInfo.layer_count_or_depth = Depth;
	else if (m_Type == F_GPU_TEXTURE_2D_ARRAY)
		TextureInfo.layer_count_or_depth = m_Depth;
	else
		TextureInfo.layer_count_or_depth = 1;

	m_pSDLTexture = SDL_CreateGPUTexture(m_pSDLDevice, &TextureInfo);

	// Stage all provided mip levels for upload
	const int BytesPerPixel = GetFormatBytesPerPixel(m_Format);
	for (int i = 0; i < nMipLevels; i++)
	{
		if (Desc.m_aData[i] == nullptr)
			continue;

		if (m_Type == F_GPU_TEXTURE_CUBE)
		{
			// m_aData is packed as 6 consecutive faces (+X,-X,+Y,-Y,+Z,-Z)
			const size_t FaceSize = GetMipWidth(i) * GetMipHeight(i) * BytesPerPixel;
			const uint8* pFaceData = static_cast<const uint8*>(Desc.m_aData[i]);
			for (int iFace = 0; iFace < F_GPU_CUBE_FACE_COUNT; iFace++)
				StageUpload(pFaceData + iFace * FaceSize, BytesPerPixel, i, iFace, 1);
		}
		else if (m_Type == F_GPU_TEXTURE_2D_ARRAY)
		{
			// m_aData is packed as NumLayers consecutive layers
			const size_t LayerSize = GetMipWidth(i) * GetMipHeight(i) * BytesPerPixel;
			const uint8* pLayerData = static_cast<const uint8*>(Desc.m_aData[i]);
			for (int iLayer = 0; iLayer < int(m_Depth); iLayer++)
				StageUpload(pLayerData + iLayer * LayerSize, BytesPerPixel, i, iLayer, 1);
		}
		else if (m_Type == F_GPU_TEXTURE_3D)
		{
			// m_aData contains all depth slices packed, upload the full volume at once
			const int MipDepth = FMax(1, Depth >> i);
			StageUpload(Desc.m_aData[i], BytesPerPixel, i, 0, MipDepth);
		}
		else
		{
			StageUpload(Desc.m_aData[i], BytesPerPixel, i, 0, 1);
		}
	}

	SDL_DestroyProperties(Props);
}

// ----------------------------------------------------------------
// Function:	~FGpuTexture_SDL
// Description:	N/A
// ----------------------------------------------------------------
FGpuTexture_SDL::~FGpuTexture_SDL()
{
	for (int i = 0; i < m_nPendingUploads; i++)
		SDL_ReleaseGPUTransferBuffer(m_pSDLDevice, m_aPendingUploads[i].m_pTransferBuffer);
	if (m_pSDLTexture)
		SDL_ReleaseGPUTexture(m_pSDLDevice, m_pSDLTexture);
}

// ----------------------------------------------------------------
// Function:	Release
// Description:	N/A
// ----------------------------------------------------------------
void FGpuTexture_SDL::Release()
{
	m_pContext->Delete(this);
}

// ----------------------------------------------------------------
// Function:	StageUpload
// Description:	Stage new pixel data for upload to an existing GPU texture
// ----------------------------------------------------------------
void FGpuTexture_SDL::StageUpload(const void* pData, int BytesPerPixel, int MipLevel, int LayerOrDepthSlice, int DepthSliceCount)
{
	const int MipWidth = GetMipWidth(MipLevel);
	const int MipHeight = GetMipHeight(MipLevel);
	const int DataSize = MipWidth * MipHeight * DepthSliceCount * BytesPerPixel;

	SDL_GPUTransferBufferCreateInfo TransferBufferInfo{};
	TransferBufferInfo.size = DataSize;
	TransferBufferInfo.usage = SDL_GPU_TRANSFERBUFFERUSAGE_UPLOAD;

	SDL_GPUTransferBuffer* pTransferBuffer = SDL_CreateGPUTransferBuffer(m_pSDLDevice, &TransferBufferInfo);

	void* pMapped = SDL_MapGPUTransferBuffer(m_pSDLDevice, pTransferBuffer, false);
	FMemory::Copy(pMapped, pData, DataSize);
	SDL_UnmapGPUTransferBuffer(m_pSDLDevice, pTransferBuffer);

	F_ASSERT(m_nPendingUploads < MAX_PENDING_UPLOADS);
	LPendingUpload& rUpload = m_aPendingUploads[m_nPendingUploads++];

	rUpload = {};
	rUpload.m_pTransferBuffer = pTransferBuffer;
	rUpload.m_MipLevel = MipLevel;
	rUpload.m_LayerOrDepthSlice = LayerOrDepthSlice;
	rUpload.m_DepthSliceCount = DepthSliceCount;
}

// ----------------------------------------------------------------
// Function:	StageSubUpload
// Description:	Stage a sub-region upload to an existing GPU texture
// ----------------------------------------------------------------
void FGpuTexture_SDL::StageSubUpload(const void* pData, int SrcRowPitch, int BytesPerPixel, int X, int Y, int Width, int Height, int MipLevel, int LayerOrDepthSlice)
{
	const int RowBytes = Width * BytesPerPixel;
	const int DataSize = RowBytes * Height;

	SDL_GPUTransferBufferCreateInfo TransferBufferInfo{};
	TransferBufferInfo.size = DataSize;
	TransferBufferInfo.usage = SDL_GPU_TRANSFERBUFFERUSAGE_UPLOAD;

	SDL_GPUTransferBuffer* pTransferBuffer = SDL_CreateGPUTransferBuffer(m_pSDLDevice, &TransferBufferInfo);

	uint8* pMapped = static_cast<uint8*>(SDL_MapGPUTransferBuffer(m_pSDLDevice, pTransferBuffer, false));
	const uint8* pSrcRow = static_cast<const uint8*>(pData);

	for (int y = 0; y < Height; y++)
	{
		FMemory::Copy(pMapped + y * RowBytes, pSrcRow, RowBytes);
		pSrcRow += SrcRowPitch;
	}

	SDL_UnmapGPUTransferBuffer(m_pSDLDevice, pTransferBuffer);

	F_ASSERT(m_nPendingUploads < MAX_PENDING_UPLOADS);
	LPendingUpload& rUpload = m_aPendingUploads[m_nPendingUploads++];

	rUpload = {};
	rUpload.m_pTransferBuffer = pTransferBuffer;
	rUpload.m_MipLevel = MipLevel;
	rUpload.m_LayerOrDepthSlice = LayerOrDepthSlice;
	rUpload.m_DepthSliceCount = 1;
	rUpload.m_X = X;
	rUpload.m_Y = Y;
	rUpload.m_Width = Width;
	rUpload.m_Height = Height;
}

// ----------------------------------------------------------------
// Function:	FlushUpload
// Description:	Issue all pending texture upload commands in a copy pass and release transfer buffers
// ----------------------------------------------------------------
void FGpuTexture_SDL::FlushUpload(SDL_GPUCopyPass* pCopyPass)
{
	for (int i = 0; i < m_nPendingUploads; i++)
	{
		const LPendingUpload& rUpload = m_aPendingUploads[i];
		F_ASSERT(rUpload.m_pTransferBuffer != nullptr);
		const int MipLevel = rUpload.m_MipLevel;
		const int MipWidth = GetMipWidth(MipLevel);
		const int MipHeight = GetMipHeight(MipLevel);

		SDL_GPUTextureTransferInfo Source{};
		Source.transfer_buffer = rUpload.m_pTransferBuffer;
		Source.offset = 0;
		Source.pixels_per_row = rUpload.m_Width > 0 ? rUpload.m_Width : MipWidth;
		Source.rows_per_layer = rUpload.m_Height > 0 ? rUpload.m_Height : MipHeight;

		SDL_GPUTextureRegion Destination{};
		Destination.texture = m_pSDLTexture;
		Destination.mip_level = rUpload.m_MipLevel;
		Destination.x = rUpload.m_X;
		Destination.y = rUpload.m_Y;
		Destination.w = rUpload.m_Width > 0 ? rUpload.m_Width : MipWidth;
		Destination.h = rUpload.m_Height > 0 ? rUpload.m_Height : MipHeight;

		if (m_Type == F_GPU_TEXTURE_CUBE)
		{
			Destination.layer = rUpload.m_LayerOrDepthSlice;
			Destination.z = 0;
			Destination.d = 1;
		}
		else if (m_Type == F_GPU_TEXTURE_2D_ARRAY)
		{
			Destination.layer = rUpload.m_LayerOrDepthSlice;
			Destination.z = 0;
			Destination.d = 1;
		}
		else if (m_Type == F_GPU_TEXTURE_3D)
		{
			Destination.layer = 0;
			Destination.z = rUpload.m_LayerOrDepthSlice;
			Destination.d = rUpload.m_DepthSliceCount;
		}
		else
		{
			Destination.layer = 0;
			Destination.z = 0;
			Destination.d = 1;
		}

		SDL_UploadToGPUTexture(pCopyPass, &Source, &Destination, false);
		SDL_ReleaseGPUTransferBuffer(m_pSDLDevice, rUpload.m_pTransferBuffer);
	}

	m_nPendingUploads = 0;
}

// ----------------------------------------------------------------
// Function:	Get
// Description:	N/A
// ----------------------------------------------------------------
FGpuTexture_SDL* FGpuTexture_SDL::Get(FGpuTexture* pTexture)
{
	return static_cast<FGpuTexture_SDL*>(ResolveTexture(pTexture));
}
