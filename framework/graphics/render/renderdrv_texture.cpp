// ----------------------------------------------------------------
// File: renderdrv_texture.cpp
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#include <framework/base/io/file.h>
#include <framework/graphics/raster/bitmap.h>
#include "renderdrv.h"

// ----------------------------------------------------------------
// Function:	TranslateBitmapFormat
// Description: N/A
// ----------------------------------------------------------------
static FRenderTextureFormat TranslateBitmapFormat(const FBitmap& Bitmap)
{
	switch (Bitmap.GetFormat())
	{
		case FBitmap::FMT_GREY8:
			return F_RENDER_TEXTURE_FMT_R8;
		case FBitmap::FMT_RGB8:
			return F_RENDER_TEXTURE_FMT_RGB8;
		case FBitmap::FMT_RGBA8:
			return F_RENDER_TEXTURE_FMT_RGBA8;
		case FBitmap::FMT_RGB32F:
			return F_RENDER_TEXTURE_FMT_RGB16F;
	}

	F_BREAKPOINT;
	return F_RENDER_TEXTURE_FMT_RGBA8;
}

// ----------------------------------------------------------------
// Function:	FTexture
// Description: N/A
// ----------------------------------------------------------------
FTexture::FTexture()
{
	m_Flags = 0;
	m_Width = 0;
	m_Height = 0;
	m_pLocalData = nullptr;
	m_pResource = nullptr;
}

// ----------------------------------------------------------------
// Function:	~FTexture
// Description: N/A
// ----------------------------------------------------------------
FTexture::~FTexture()
{
	Destroy();
}

// ----------------------------------------------------------------
// Function:	Create
// Description: N/A
// ----------------------------------------------------------------
bool FTexture::Create(const FBitmap& Bitmap, FRenderTextureFilter Filter, FRenderTextureClamp Clamp)
{
	F_ASSERT(Bitmap.IsValid());
	Create(Bitmap.GetWidth(), Bitmap.GetHeight(), Bitmap.GetDataPtr(), TranslateBitmapFormat(Bitmap), Filter, Clamp);
	return true;
}

// ----------------------------------------------------------------
// Function:	Create
// Description: N/A
// ----------------------------------------------------------------
bool FTexture::Create(const FString& Filename, FRenderTextureFilter Filter, FRenderTextureClamp Clamp)
{
	FBitmap Bitmap;
	FBlockFileReader Reader(Filename);

	if (Bitmap.Read(Reader))
		return Create(Bitmap, Filter, Clamp);

	return false;
}

// ----------------------------------------------------------------
// Function:	Create
// Description: N/A
// ----------------------------------------------------------------
void FTexture::Create(int Width, int Height, const void* pData, FRenderTextureFormat Format, FRenderTextureFilter Filter, FRenderTextureClamp Clamp, int Flags)
{
	Destroy();

	void* pDataCopy = nullptr;

	if (pData)
	{
		const int nBytes = Width * Height * FRenderDriver::GetFormatBytesPerPixel(Format);
		pDataCopy = new uint8 [nBytes];
		FMemCopy(pDataCopy, pData, nBytes);
	}

	m_Width = Width;
	m_Height = Height;
	m_Format = Format;
	m_Filter = Filter;
	m_Clamp = Clamp;
	m_Flags = Flags;

	m_pLocalData = pDataCopy;
}

// ----------------------------------------------------------------
// Function:	Destroy
// Description: N/A
// ----------------------------------------------------------------
void FTexture::Destroy()
{
	delete [] (uint8*)m_pLocalData.Exchange(nullptr);

	if (m_pResource)
	{
		m_pResource->OnDestroy();
		m_pResource = nullptr;
	}
}
