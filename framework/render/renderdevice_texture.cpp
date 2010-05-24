// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// File: renderdevice_texture.cpp
//
// Copyright (C) Markus Buretorp
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

#include "renderdevice.h"

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	TranslateImageFormat
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
static ERenderDeviceFmtColor RD_TranslateImageFormat(const FImage &Image)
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
	m_Width = 0;
	m_Height = 0;
	m_pData = 0x0;
	m_pHandle = 0x0;
	m_bDirty = false;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	~FTexture
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
FTexture::~FTexture()
{
	FDelete [] m_pData;
	m_pData = 0x0;

	if (m_pHandle)
		m_pHandle->OnDestory();
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	Create
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void FTexture::Create(const FImage &Image, ERenderDeviceTexFilter Filter, ERenderDeviceTexClamp Clamp)
{
	F_ASSERT(Image.IsValid());

	// FIXME: Remove this memory allocation
	int nBytes = Image.GetDataSize();
	void *pData = new uint8 [nBytes];
	FMemCopy(pData, Image.GetDataPtr(), nBytes);

	Create(Image.GetWidth(), Image.GetHeight(), pData, RD_TranslateImageFormat(Image), Filter, Clamp);
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	Create
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void FTexture::Create(int Width, int Height, const void *pData, ERenderDeviceFmtColor Format, ERenderDeviceTexFilter Filter, ERenderDeviceTexClamp Clamp)
{
	m_pData = pData;
	m_Width = Width;
	m_Height = Height;
	m_Format = Format;
	m_Filter = Filter;
	m_Clamp = Clamp;

	FAtomicExchange(m_bDirty, true);
}
