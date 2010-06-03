// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// File: renderdevice_texture.cpp
//
// Copyright (C) Markus Buretorp
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

#include <framework/base/file.h>
#include <framework/render/image.h>
#include "renderdevice.h"
#include "texture.h"

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	TranslateImageFormat
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
static ERenderDeviceTexFormat RD_TranslateImageFormat(const FImage &Image)
{
	switch (Image.GetFormat())
	{
		case FImage::FMT_GREY8:
			return RD_FMT_R8;
		case FImage::FMT_RGB8:
			return RD_FMT_RGB8;
		case FImage::FMT_RGBA8:
			return RD_FMT_RGBA8;
	}

	F_BREAKPOINT;
	return RD_FMT_RGBA8;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	FTexture
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
FTexture::FTexture()
{
	m_Flags = 0;
	m_Width = 0;
	m_Height = 0;
	m_pData = 0x0;
	m_pHandle = 0x0;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	~FTexture
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
FTexture::~FTexture()
{
	Destroy();
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	Create
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
bool FTexture::Create(const FImage &Image, ERenderDeviceTexFilter Filter, ERenderDeviceTexClamp Clamp)
{
	F_ASSERT(Image.IsValid());
	Create(Image.GetWidth(), Image.GetHeight(), Image.GetDataPtr(), RD_TranslateImageFormat(Image), Filter, Clamp);
	return true;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	Create
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
bool FTexture::Create(const FString &Filename, ERenderDeviceTexFilter Filter, ERenderDeviceTexClamp Clamp)
{
	FImage Image;
	FBlockFileReader Reader(Filename);

	if (Image.Load(Reader))
		return Create(Image, Filter, Clamp);

	return false;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	Create
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void FTexture::Create(int Width, int Height, const void *pData, ERenderDeviceTexFormat Format, ERenderDeviceTexFilter Filter, ERenderDeviceTexClamp Clamp, int Flags)
{
	Destroy();

	void *pDataCopy = 0x0;

	if (pData)
	{
		int nBytes = Width * Height * FRenderDevice::GetFormatBytesPerPixel(Format);
		pDataCopy = FNew uint8 [nBytes];
		FMemCopy(pDataCopy, pData, nBytes);
	}

	m_Width = Width;
	m_Height = Height;
	m_Format = Format;
	m_Filter = Filter;
	m_Clamp = Clamp;
	m_Flags = Flags;

	FAtomicExchange(m_pData, pDataCopy);
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	Destroy
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void FTexture::Destroy()
{
	FDelete [] FAtomicExchange(m_pData, 0x0);
	
	if (m_pHandle)
	{
		m_pHandle->OnDestroy();
		m_pHandle = 0x0;
	}
}
