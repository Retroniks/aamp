// ----------------------------------------------------------------
// File: image.cpp
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#include <pnglite/pnglite.h>
#include <stb_image/stb_image.c>

#include <framework/base/libc.h>
#include <framework/base/system.h>
#include <framework/base/stream.h>
#include <framework/base/fixedarray.h>
#include "image.h"

static uint PNGReadCallback(void* output, size_t size, size_t numel, void* pStream)
{
	if (output == 0x0)
	{
		((NFramework::CInputStream*)pStream)->Seek(NFramework::CInputStream::S_CURRENT, size * numel);
		return 0;
	}
	else
		return ((NFramework::CInputStream*)pStream)->Read(output, size * numel);
}

static uint PNGWriteCallback(void* output, size_t size, size_t numel, void* pStream)
{
	if (output == 0x0)
	{
		FW_ASSERT(false);
		//((NFramework::COutputStream*)pStream)->Seek(NFramework::CInputStream::S_CURRENT, size * numel);
		return 0;
	}
	else
		return ((NFramework::COutputStream*)pStream)->Write(output, size * numel);
}

static int8 FormatToBppTable[NFramework::CImage::MAX_FORMATS] = { 0, 1, 2, 2, 3, 4 };

// ----------------------------------------------------------------
// Name:		CImage
// Description: None
// ----------------------------------------------------------------
NFramework::CImage::CImage()
{
	m_Width = m_Height = 0;
	m_BytesPerPixel = 0;
	m_Format = FORMAT_UNASSIGNED;
	m_pData = 0x0;
}

// ----------------------------------------------------------------
// Name:		~CImage
// Description: None
// ----------------------------------------------------------------
NFramework::CImage::~CImage()
{
	Destroy();
}

// ----------------------------------------------------------------
// Name:		Create
// Description: None
// ----------------------------------------------------------------
bool NFramework::CImage::Create(EFormat Format, int Width, int Height)
{
	Destroy();

	FW_ASSERT(Format >= 0 && Format < MAX_FORMATS);

	m_Width = Width;
	m_Height = Height;
	m_Format = Format;
	m_BytesPerPixel = FormatToBppTable[Format];

	m_pData = new uint8 [m_Width * m_Height * m_BytesPerPixel];

	return m_pData != 0x0;
}

// ----------------------------------------------------------------
// Name:		Load
// Description: None
// ----------------------------------------------------------------
bool NFramework::CImage::Load(CInputStream &Stream)
{
	if (!Stream.IsReady())
		return false;

	CStaticString Format = Stream.GetFormat();

	if (Format == "png")
	{
		png_t png;
		png_init(0, 0);

		if (png_open(&png, PNGReadCallback, &Stream) == PNG_NO_ERROR)
		{
			bool Success = true;

			if (png.bpp == 3)
				Create(FORMAT_RGB8, png.width, png.height);
			else if (png.bpp == 4)
				Create(FORMAT_RGBA8, png.width, png.height);
			else
				Success = false;

			if (Success)
			{
				if (png_get_data(&png, m_pData) != PNG_NO_ERROR || png.color_type != PNG_TRUECOLOR)
				{
					Destroy();
					return false;
				}
			}

			return Success;
		}
	}
	else if (Format == "jpg" || Format == "jpeg" || Format == "tga" || Format == "bmp")
	{
		int Width, Height, BytesPerPixel;
		int Size = Stream.GetSize() - Stream.GetPosition();
		TFixedArray<uint8> Data(Size);

		Stream.Read(Data.GetPointer(), Size);

		uint8 *pImageData = stbi_load_from_memory(Data.GetPointer(), Size, &Width, &Height, &BytesPerPixel, STBI_default);

		if (pImageData)
		{
			bool Success = true;

			if (BytesPerPixel == 3)
				Create(FORMAT_RGB8, Width, Height);
			else if (BytesPerPixel == 4)
				Create(FORMAT_RGBA8, Width, Height);
			else
				Success = false;

			if (Success)
				MemCopy(m_pData, pImageData, m_Width * m_Height * m_BytesPerPixel);

			stbi_image_free(pImageData);

			return Success;
		}
	}

	return false;
}

// ----------------------------------------------------------------
// Name:		Save
// Description: None
// ----------------------------------------------------------------
bool NFramework::CImage::Save(COutputStream &Stream)
{
	if (!Stream.IsReady())
		return false;

	CStaticString Format = Stream.GetFormat();

	if (Format == "png")
	{
		png_t png;
		png_init(0, 0);

		if (png_open_write(&png, PNGWriteCallback, &Stream) == PNG_NO_ERROR)
		{
			if (png_set_data(&png, m_Width, m_Height, 8, PNG_TRUECOLOR, m_pData) == PNG_NO_ERROR)
				return true;
			else
				return false;
		}
	}

	return true;
}

// ----------------------------------------------------------------
// Name:		Destroy
// Description: None
// ----------------------------------------------------------------
void NFramework::CImage::Destroy()
{
	m_Width = m_Height = 0;
	m_BytesPerPixel = 0;
	m_Format = FORMAT_UNASSIGNED;
	SafeArrayDelete(m_pData);
}

// ----------------------------------------------------------------
// Name:		ClearToBlack
// Description: None
// ----------------------------------------------------------------
void NFramework::CImage::ClearToBlack()
{
	MemFill(m_pData, 0, m_Width*m_Height*m_BytesPerPixel);
}

// ----------------------------------------------------------------
// Name:		ClearToColor
// Description: None
// ----------------------------------------------------------------
void NFramework::CImage::ClearToColor(color_t Color)
{
	for (int y = 0; y < m_Height; y++)
		for (int x = 0; x < m_Width; x++)
			SetPixel(x, y, Color);
}

// ----------------------------------------------------------------
// Name:		SetPixel
// Description: None
// ----------------------------------------------------------------
void NFramework::CImage::SetPixel(int x, int y, color_t Color)
{
	FW_ASSERT(m_pData != 0x0 && x >= 0 && x < m_Width && y >= 0 && y < m_Height);

	int Index = m_BytesPerPixel * (y * m_Width + x);

	for (int i = 0; i < m_BytesPerPixel; i++)
	{
		m_pData[Index++] = Color & 0xFF;
		Color >>= 8;
	}
}

// ----------------------------------------------------------------
// Name:		MakeColor
// Description: Construct a color with this image color format
//				Input is always 8-bit (0 - 255)
// ----------------------------------------------------------------
NFramework::CImage::color_t NFramework::CImage::MakeColor(int r, int g, int b, int a)
{
	if (m_Format == FORMAT_RGB8 || m_Format == FORMAT_RGBA8)
		return (a<<24) | (b<<16) | (g<<8) | r;

	if (m_Format == FORMAT_R5G6B5)
	{
		FW_BREAKPOINT(); // Implement me
		r >>= 3;
		g >>= 2;
		b >>= 2;
		return (b<<11) | (g<<5) | r;
	}

	if (m_Format == FORMAT_R5G5B5A1)
		FW_BREAKPOINT(); // Implement me

	return r;
}

// ----------------------------------------------------------------
// Name:		IsOk
// Description: None
// ----------------------------------------------------------------
bool NFramework::CImage::IsOk() const
{
	return m_Width > 0 && m_Height > 0;
}

// ----------------------------------------------------------------
// Name:		SetRawData
// Description: None
// ----------------------------------------------------------------
void NFramework::CImage::SetRawData(uint8 *pData)
{
	FW_ASSERT(m_pData != 0x0 && pData != 0x0);
	MemCopy(m_pData, pData, m_Width * m_Height * m_BytesPerPixel);
}
