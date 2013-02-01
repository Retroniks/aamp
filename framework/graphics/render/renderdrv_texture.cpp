// ----------------------------------------------------------------
// File: renderdrv_texture.cpp
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#include <framework/base/io/file.h>
#include <framework/graphics/raster/image.h>
#include "renderdrv.h"

// ----------------------------------------------------------------
// Function:	TranslateImageFormat
// Description: N/A
// ----------------------------------------------------------------
static FRenderTextureFormat F_RENDER_TranslateImageFormat(const FImage& Image)
{
	switch (Image.GetFormat())
	{
		case FImage::FMT_GREY8:
			return F_RENDER_TEXTURE_FMT_R8;
		case FImage::FMT_RGB8:
			return F_RENDER_TEXTURE_FMT_RGB8;
		case FImage::FMT_RGBA8:
			return F_RENDER_TEXTURE_FMT_RGBA8;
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
bool FTexture::Create(const FImage& Image, FRenderTextureFilter Filter, FRenderTextureClamp Clamp)
{
	F_ASSERT(Image.IsValid());
	Create(Image.GetWidth(), Image.GetHeight(), Image.GetDataPtr(), F_RENDER_TranslateImageFormat(Image), Filter, Clamp);
	return true;
}

// ----------------------------------------------------------------
// Function:	Create
// Description: N/A
// ----------------------------------------------------------------
bool FTexture::Create(const FString& Filename, FRenderTextureFilter Filter, FRenderTextureClamp Clamp)
{
	FImage Image;
	FBlockFileReader Reader(Filename);

	if (Image.Load(Reader))
		return Create(Image, Filter, Clamp);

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
		int nBytes = Width * Height * FRenderDriver::GetFormatTexelSize(Format);
		pDataCopy = FNew uint8 [nBytes];
		FMemCopy(pDataCopy, pData, nBytes);
	}

	m_Width = Width;
	m_Height = Height;
	m_Format = Format;
	m_Filter = Filter;
	m_Clamp = Clamp;
	m_Flags = Flags;

	FAtomicExchange(m_pLocalData, pDataCopy);
}

// ----------------------------------------------------------------
// Function:	Destroy
// Description: N/A
// ----------------------------------------------------------------
void FTexture::Destroy()
{
	FDelete [] FAtomicExchange(m_pLocalData, nullptr);

	if (m_pResource)
	{
		m_pResource->OnDestroy();
		m_pResource = nullptr;
	}
}
