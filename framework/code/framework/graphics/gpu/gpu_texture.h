// ----------------------------------------------------------------
// File: gpu_texture.h
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#pragma once

#include <framework/base/math/vec2.h>
#include "gpu_types.h"
#include "gpu_resource.h"

class FBitmap;
class FString;
template <typename> class FArrayView;

// ----------------------------------------------------------------
// Struct:		FGpuTextureDesc
// Description:	Texture descriptor
// ----------------------------------------------------------------
struct FGpuTextureDesc
{
	// Utility function to load from bitmap, bTemporaryBitmap means the bitmap data will be copied otherwise referenced
	bool LoadBitmap(const FBitmap& Bitmap, bool bGenerateMips, bool bTemporaryBitmap = true);
	// Utility function to load from bitmap file
	bool LoadBitmapFile(const FString& Filepath, bool bGenerateMips);
	// Utility function to load a cubemap from 6 bitmaps ordered (+X,-X,+Y,-Y,+Z,-Z). All faces must be square and identical in size/format
	bool LoadCubeBitmaps(const FBitmap (&aBitmaps)[6], bool bGenerateMips);
	// Utility function to load a cubemap from 6 bitmap files ordered (+X,-X,+Y,-Y,+Z,-Z)
	bool LoadCubeBitmapFiles(const FString (&aFilepaths)[6], bool bGenerateMips);
	// Utility function to load a 2D array texture from a view of bitmaps. All layers must be identical in size and format
	bool LoadArrayBitmaps(const FArrayView<const FBitmap>& Bitmaps, bool bGenerateMips);
	// Utility function to load a 2D array texture from view of bitmap filepaths. All layers must be identical in size and format
	bool LoadArrayBitmapFiles(const FArrayView<const FString>& Filepaths, bool bGenerateMips);
	// Validate texture descriptor, returns true if valid
	bool Validate() const;
	// Returns the byte size of the initialization data for a mip level, all layers included
	size_t GetMipDataSize(int iMip) const;

	// Texture type
	FGpuTextureType m_Type = F_GPU_TEXTURE_2D;
	// Texture format
	FGpuTextureFormat m_Format = F_GPU_TEXTURE_FORMAT_RGBA8;
	// Initialization data for each mipmap. For cubemaps all 6 faces packed sequentially (+X,-X,+Y,-Y,+Z,-Z)
	const void* m_aData[F_GPU_MAX_MIP_LEVELS] = {};
	// Texture width
	uint16 m_Width = 0;
	// Texture height
	uint16 m_Height = 0;
	// Depth for 3D textures
	uint16 m_Depth = 0;
	// Texture flags (FGpuTextureFlag)
	uint16 m_Flags = 0;
	// Free data on destruction
	bool m_bFreeData = false;
	// When the GPU texture is created
	FGpuResourceCreateMode m_CreateMode = FGpuResourceCreateMode::IMMEDIATE;
};

// ----------------------------------------------------------------
// Class:		FGpuTexture
// Description:	N/A
// ----------------------------------------------------------------
class FGpuTexture : public FGpuNativeResource
{
public:
	// Returns whether a native GPU texture backs this texture yet
	virtual bool IsResident() const { return true; }

	// Returns texture type
	FGpuTextureType GetType() const { return m_Type; }
	// Returns texture width
	int GetWidth() const { return m_Width; }
	// Returns texture height
	int GetHeight() const { return m_Height; }
	// Returns the number of mip levels allocated for this texture
	int GetNumMipLevels() const { return HasMipmaps() ? GetNumMipLevels(m_Width, m_Height, m_Type == F_GPU_TEXTURE_3D ? m_Depth : 0) : 1; }
	// Returns texture width at a specific mip level, clamped to minimum 1
	int GetMipWidth(int MipLevel = 0) const { return FMax(1, int(m_Width) >> MipLevel); }
	// Returns texture height at a specific mip level, clamped to minimum 1
	int GetMipHeight(int MipLevel = 0) const { return FMax(1, int(m_Height) >> MipLevel); }
	// Returns texture depth
	int GetDepth() const { return m_Depth; }
	// Returns texture dimensions
	ivec2 GetDimensions() const { return ivec2(GetWidth(), GetHeight()); }
	// Returns texture dimensions at a specific mip level, clamped to minimum 1x1
	ivec2 GetMipDimensions(int MipLevel) const { return ivec2(GetMipWidth(MipLevel), GetMipHeight(MipLevel)); }
	// Returns texture format
	FGpuTextureFormat GetFormat() const { return m_Format; }
	// Returns true if this is a depth texture
	bool IsDepthTexture() const { return (m_Format & F_GPU_TEXTURE_BIT_ZFMT) != 0; }
	// Returns true if texture has mipmap levels allocated
	bool HasMipmaps() const { return (m_Flags & F_GPU_TEXTURE_FLAG_MIPMAPS) != 0; }
	// Returns true if texture supports read-write compute storage access
	bool IsStorageRW() const { return (m_Flags & F_GPU_TEXTURE_FLAG_STORAGE_RW) != 0; }

	// Returns the number of mip levels for a texture of the given dimensions
	static int GetNumMipLevels(int Width, int Height, int Depth);
	// Returns the number of bytes per texel of specific color format
	static int GetFormatBytesPerPixel(FGpuTextureFormat);
	// Returns true if the format is sampled as integers rather than as floating point values
	static bool IsIntegerFormat(FGpuTextureFormat);

protected:
	// Only the GPU context can create textures
	FGpuTexture(const FGpuTextureDesc& Desc);
	// Returns the backend texture to bind, never null (GPU thread only)
	virtual FGpuTexture* ResolveTexture() { return this; }
	// Resolve queued-resource indirection and return the native texture, null when pTexture is null
	static FGpuTexture* ResolveTexture(FGpuTexture* pTexture);

protected:
	// Texture type
	FGpuTextureType m_Type = F_GPU_TEXTURE_2D;
	// Texture format
	FGpuTextureFormat m_Format = F_GPU_TEXTURE_FORMAT_RGBA8;
	// Texture width
	uint16 m_Width = 0;
	// Texture height
	uint16 m_Height = 0;
	// Texture depth
	uint16 m_Depth = 0;
	// Texture flags (FGpuTextureFlag)
	uint16 m_Flags = 0;
};
