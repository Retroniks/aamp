// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// File: texture.h
//
// Copyright (C) Markus Buretorp
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

#ifndef FRAMEWORK_TEXTURE_H
#define FRAMEWORK_TEXTURE_H

#include <framework/base/array.h>
#include <framework/base/smartptr.h>
#include <framework/render/renderdevice.h>

class FImage;
class FInputStream;

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Class:		FTexture
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
class FTexture : public FClass
{
	F_CLASS_DECLARE(FTexture, FClass);

public:
	FTexture();
	virtual ~FTexture();

	// Creates a color texture
	bool Create(const FImage&, ERenderDeviceTexFilter Filter, ERenderDeviceTexClamp Clamp);
	// Creates a color texture from file
	bool Create(const FString& Filename, ERenderDeviceTexFilter Filter, ERenderDeviceTexClamp Clamp);
	// Creates a texture
	void Create(int Width, int Height, const void* pData, ERenderDeviceTexFormat Format, ERenderDeviceTexFilter Filter, ERenderDeviceTexClamp Clamp, int Flags = 0);
	// Destroys texture
	void Destroy();

	// Returns texture width
	int GetWidth() const { return m_Width; }
	// Returns texture height
	int GetHeight() const { return m_Height; }
	// Returns texture dimensions
	ivec2 GetDimensions() const { return ivec2(m_Width, m_Height); }
	// Returns true if this is a depth texture
	bool IsDepthTexture() const { return (m_Format & RD_ZFMT_BIT) != 0; }
	// Returns true if texture has mipmap filtering enabled
	inline bool HasMipmapFilter() const;
	// Returns true if texture has bilinear filtering enabled
	inline bool HasBilinearFilter() const;

public:
	FRenderResource F_ALIGN(4)* m_pHandle;
	atomic_voidp m_pData;

	int16 m_Width;
	int16 m_Height;
	int16 m_Flags;

	ERenderDeviceTexFormat m_Format : 16;
	ERenderDeviceTexFilter m_Filter : 8;
	ERenderDeviceTexClamp m_Clamp : 8;
};

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	HasMipmapFilter
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
bool FTexture::HasMipmapFilter() const
{
	return (m_Filter & RD_TEXTURE_FILTER_MIPBIT) != 0;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	HasBilinearFilter
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
bool FTexture::HasBilinearFilter() const
{
	return m_Filter == RD_TEXTURE_FILTER_BILINEAR || m_Filter == RD_TEXTURE_FILTER_BILINEAR_MIPMAP;
}

typedef FWeakPtr<FTexture> FTextureWP;
typedef FSharedPtr<FTexture> FTextureSP;

#endif
