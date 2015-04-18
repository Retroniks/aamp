// ----------------------------------------------------------------
// File: gpu_texture.h
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#pragma once

#include <framework/base/class.h>
#include <framework/base/math/vec2.h>
#include <framework/base/math/vec3.h>
#include <framework/base/concurrency/atomic.h>
#include <framework/graphics/util/color.h>
#include "gpu_types.h"
#include "gpu_resource.h"

class FString;
class FBitmap;

// ----------------------------------------------------------------
// Class:		FTexture
// Description: N/A
// ----------------------------------------------------------------
class FTexture : public FClass
{
	F_CLASS_DECLARE(FTexture, FClass);

public:
	FTexture();
	virtual ~FTexture();

	// Creates a color texture
	bool Create(const FBitmap&, FRenderTextureFilter Filter, FRenderTextureClamp Clamp);
	// Creates a color texture from file
	bool Create(const FString& Filename, FRenderTextureFilter Filter, FRenderTextureClamp Clamp);
	// Creates a texture
	void Create(int Width, int Height, const void* pData, FRenderTextureFormat Format, FRenderTextureFilter Filter, FRenderTextureClamp Clamp, int Flags = 0);
	// Destroys texture
	void Destroy();

	// Returns texture width
	int GetWidth(int iMipmap = 0) const { return m_Width >> iMipmap; }
	// Returns texture height
	int GetHeight(int iMipmap = 0) const { return m_Height >> iMipmap; }
	// Returns texture dimensions
	ivec2 GetDimensions(int iMipmap = 0) const { return ivec2(GetWidth(iMipmap), GetHeight(iMipmap)); }
	// Returns true if this is a depth texture
	bool IsDepthTexture() const { return (m_Format & R_RENDER_ZFMT_BIT) != 0; }
	// Returns true if texture has mipmap filtering enabled
	bool HasMipmapFilter() const { return (m_Filter & F_RENDER_MIPMAP_BIT) != 0; }
	// Returns true if texture has bilinear filtering enabled
	bool HasBilinearFilter() const { return m_Filter == F_RENDER_TEXTURE_FILTER_BILINEAR || m_Filter == F_RENDER_TEXTURE_FILTER_BILINEAR_MIPMAP; }

	// Sets the linear average color
	void SetLinearAverage(const FColor128f& LinearAverage) { m_LinearAverage = LinearAverage; }
	// Returns the linear average color (if calculated)
	FColor128f GetLinearAverage() const { return m_LinearAverage; }
	// For fetching a texel on the CPU. This will not work if the texture have been used for rendering
	vec3 FetchTexel(fp32 u, fp32 v) const;

	// Returns the number of bytes per texel of specific color format
	static int GetFormatBytesPerPixel(FRenderTextureFormat);

public:
	FAtomicPointer m_pLocalData;
	FRenderBackendResource* m_pResource;

	FColor128f m_LinearAverage;
	int16 m_Width;
	int16 m_Height;
	int16 m_Flags;

	FRenderTextureFormat m_Format : 16;
	FRenderTextureFilter m_Filter : 8;
	FRenderTextureClamp m_Clamp : 8;
};
