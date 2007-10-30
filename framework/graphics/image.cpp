// ----------------------------------------------------------------
// File: image.cpp
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#include <framework/external/pnglite/pnglite.h>

#include <framework/base/stream.h>
#include "image.h"

static uintr PNGReadCallback(void* output, size_t size, size_t numel, void* pStream)
{
	return ((NFramework::CInputStream*)pStream)->Read(output, size * numel);
}

// ----------------------------------------------------------------
// Name:		CImage
// Description: None
// ----------------------------------------------------------------
NFramework::CImage::CImage()
{

}

// ----------------------------------------------------------------
// Name:		~CImage
// Description: None
// ----------------------------------------------------------------
NFramework::CImage::~CImage()
{

}

// ----------------------------------------------------------------
// Name:		Load
// Description: None
// ----------------------------------------------------------------
bool NFramework::CImage::Load(CInputStream &Stream)
{
	if (Stream.GetDataFormat() == "png")
	{
		png_t png;

		png_init(0, 0);
		png_open(&png, PNGReadCallback, &Stream);
	}

	return false;
}

// ----------------------------------------------------------------
// Name:		Fill
// Description: None
// ----------------------------------------------------------------
void NFramework::CImage::Fill(color_t Color)
{
	for (int i = m_Width*m_Height-1; i >= 0; i--)
	{

	}
}

// ----------------------------------------------------------------
// Name:		SetPixel
// Description: None
// ----------------------------------------------------------------
void NFramework::CImage::SetPixel(int x, int y, color_t Color)
{
	Assert(m_pData != 0x0 && x >= 0 && x < m_Width && y >= 0 && y < m_Height);

	int Index = m_BytesPerPixel * (y * m_Width + x);

	for (int i = 0; i < m_BytesPerPixel; i++)
	{
		m_pData[Index++] = Color & 0xFF;
		Color >>= 8;
	}
}

// ----------------------------------------------------------------
// Name:		MakeColor
// Description: Construct a gray scale color
//				Input is always 8-bit (0 - 255)
// ----------------------------------------------------------------
NFramework::CImage::color_t NFramework::CImage::MakeColor(int i)
{
	if (m_Format & (FORMAT_RGB8 | FORMAT_RGBA8))
		return (255<<24) | (i<<16) | (i<<8) | i;

	if (m_Format & FORMAT_R5G6B5)
		Breakpoint(); // Implement me

	if (m_Format & FORMAT_R5G5B5A1)
		Breakpoint(); // Implement me

	return i;
}

// ----------------------------------------------------------------
// Name:		MakeColor
// Description: Construct a color with this image color format
//				Input is always 8-bit (0 - 255)
// ----------------------------------------------------------------
NFramework::CImage::color_t NFramework::CImage::MakeColor(int r, int g, int b, int a)
{
	if (m_Format & (FORMAT_RGB8 | FORMAT_RGBA8))
		return (a<<24) | (b<<16) | (g<<8) | r;

	if (m_Format & FORMAT_R5G6B5)
	{
		Breakpoint(); // Implement me
		r >>= 3;
		g >>= 2;
		b >>= 2;
		return (b<<11) | (g<<5) | r;
	}

	if (m_Format & FORMAT_R5G5B5A1)
		Breakpoint(); // Implement me

	return r;
}
