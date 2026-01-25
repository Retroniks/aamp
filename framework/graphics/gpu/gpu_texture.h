// ----------------------------------------------------------------
// File: gpu_texture.h
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#pragma once

#include <framework/base/class.h>
#include <framework/base/math/vec2.h>
#include <framework/base/math/vec3.h>
#include <framework/base/types/color.h>
#include <framework/base/types/uniqueptr.h>
#include <framework/base/concurrency/atomic.h>
#include "gpu_types.h"
#include "gpu_resource.h"

class FString;
class FBitmap;

// ----------------------------------------------------------------
// Class:		FGpuTexture
// Description: N/A
// ----------------------------------------------------------------
class FGpuTexture : public FGpuResource
{
	F_CLASS_DECLARE(FGpuTexture, FGpuResource);

	FGpuTexture();

public:
	virtual ~FGpuTexture();

	// Creates a color texture
	bool Create(const FBitmap&, FGpuTextureFilter, FGpuTextureWrap);
	// Creates a color texture from file
	bool Create(const FString& Filename, FGpuTextureFilter, FGpuTextureWrap);
	// Creates a texture
	void Create(int Width, int Height, const void* pData, FGpuTextureFormat, FGpuTextureFilter, FGpuTextureWrap, int Flags = 0);
	// Destroys texture
	void Destroy();

	// Returns texture width
	int GetWidth(int iMipmap = 0) const { return m_Width >> iMipmap; }
	// Returns texture height
	int GetHeight(int iMipmap = 0) const { return m_Height >> iMipmap; }
	// Returns texture dimensions
	ivec2 GetDimensions(int iMipmap = 0) const { return ivec2(GetWidth(iMipmap), GetHeight(iMipmap)); }
	// Returns true if this is a depth texture
	bool IsDepthTexture() const { return (m_Format & F_GPU_TEXTURE_BIT_ZFMT) != 0; }
	// Returns true if texture has mipmap filtering enabled
	bool HasMipmapFilter() const { return (m_Filter & F_GPU_TEXTURE_BIT_MIPMAP) != 0; }
	// Returns true if texture has bilinear filtering enabled
	bool HasBilinearFilter() const { return m_Filter == F_GPU_TEXTURE_FILTER_BILINEAR || m_Filter == F_GPU_TEXTURE_FILTER_BILINEAR_MIPMAP; }

	// Sets the linear average color
	void SetLinearAverage(const FColor128f& LinearAverage) { m_LinearAverage = LinearAverage; }
	// Returns the linear average color (if calculated)
	FColor128f GetLinearAverage() const { return m_LinearAverage; }
	// For fetching a texel on the CPU. This will not work if the texture have been used for rendering
	vec3 FetchTexel(fp32 u, fp32 v) const;

	// Creates a new instance
	static FGpuTexture* New() { return new FGpuTexture; }
	// Creates a new shared pointer instance
	static FSharedPtr<FGpuTexture> NewSharedPtr();
	// Creates a new unique pointer instance
	static FUniquePtr<FGpuTexture, FGpuResourceDeleter> NewUniquePtr();

	// Returns the number of bytes per texel of specific color format
	static int GetFormatBytesPerPixel(FGpuTextureFormat);

public:
	std::atomic<uint8*> m_pLocalData = nullptr;

	FColor128f m_LinearAverage;
	uint16 m_Width;
	uint16 m_Height;
	uint16 m_Flags;

	FGpuTextureFormat m_Format : 16;
	FGpuTextureFilter m_Filter : 8;
	FGpuTextureWrap m_Wrap : 8;
};

typedef FUniquePtr<FGpuTexture, FGpuResourceDeleter> FGpuTextureUniquePtr;
