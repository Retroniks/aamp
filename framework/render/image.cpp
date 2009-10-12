// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// File: image.cpp
//
// Copyright (C) Markus Buretorp
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

#include <sdk/stb_image/stb_image.c>
#include <framework/base/libc.h>
#include <framework/base/hash.h>
#include <framework/base/string.h>
#include <framework/base/system.h>
#include <framework/base/stream.h>
#include "image.h"

using namespace NFramework;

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
		F_ASSERT(false);
		//((NFramework::COutputStream*)pStream)->Seek(NFramework::CInputStream::S_CURRENT, size * numel);
		return 0;
	}
	else
		return ((NFramework::COutputStream*)pStream)->Write(output, size * numel);
}

static int8 g_pFormatToBPP[NFramework::CImage::MAX_FORMATS] = { 0, 1, 2, 2, 3, 4 };

static int32 Hash_BMP = Hash32("bmp");
static int32 Hash_TGA = Hash32("tga");
static int32 Hash_PNG = Hash32("png");
static int32 Hash_JPG = Hash32("jpg");
static int32 Hash_JPEG = Hash32("jpeg");

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	CImage
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
NFramework::CImage::CImage()
{
	m_Width = m_Height = 0;
	m_BytesPerPixel = 0;
	m_Format = FMT_UNASSIGNED;
	m_pData = 0x0;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	~CImage
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
NFramework::CImage::~CImage()
{
	Destroy();
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	Create
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
bool NFramework::CImage::Create(EFormat Format, int Width, int Height)
{
	Destroy();

	F_ASSERT(Format >= 0 && Format < MAX_FORMATS);

	m_Width = Width;
	m_Height = Height;
	m_Format = Format;
	m_BytesPerPixel = g_pFormatToBPP[Format];

	m_pData = new uint8 [m_Width * m_Height * m_BytesPerPixel];

	return m_pData != 0x0;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	Load
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
bool NFramework::CImage::Load(CInputStream &rStream)
{
	if (!rStream.IsReady())
		return false;

	int32 FormatHash = rStream.GetFormatHash();

	if (FormatHash == Hash_BMP || FormatHash == Hash_TGA || FormatHash == Hash_PNG || FormatHash == Hash_JPG || FormatHash == Hash_JPEG)
	{
		int Width, Height, BytesPerPixel;
		int Size = rStream.GetSize() - rStream.GetPosition();
		TFixedArray<uint8> Data(Size);

		rStream.Read(Data.GetPtr(), Size);

		uint8 *pImageData = stbi_load_from_memory(Data.GetPtr(), Size, &Width, &Height, &BytesPerPixel, STBI_default);

		if (pImageData)
		{
			bool bSuccess = true;

			if (BytesPerPixel == 3)
				Create(FMT_RGB8, Width, Height);
			else if (BytesPerPixel == 4)
				Create(FMT_RGBA8, Width, Height);
			else
				bSuccess = false;

			if (bSuccess)
				MemCopy(m_pData, pImageData, m_Width * m_Height * m_BytesPerPixel);

			stbi_image_free(pImageData);

			return bSuccess;
		}
	}

	return false;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	Save
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
bool NFramework::CImage::Save(const char *pFilename)
{
	if (m_Format != FMT_RGB8 && m_Format != FMT_RGBA8)
		return false;

	CString Filename = pFilename;

	if (Filename.GetLowerCase().Find(".tga"))
	{
		return stbi_write_tga(pFilename, m_Width, m_Height, m_Format == FMT_RGB8 ? STBI_rgb : STBI_rgb_alpha, m_pData) != 0;
	}

	return false;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	Destroy
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void NFramework::CImage::Destroy()
{
	m_Width = m_Height = 0;
	m_BytesPerPixel = 0;
	m_Format = FMT_UNASSIGNED;
	F_SAFEARRAYDELETE(m_pData);
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	ClearToBlack
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void NFramework::CImage::ClearToBlack()
{
	MemZero(m_pData, m_Width*m_Height*m_BytesPerPixel);
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	ClearToColor
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void NFramework::CImage::ClearToColor(ColorT Color)
{
	for (int y = 0; y < m_Height; y++)
		for (int x = 0; x < m_Width; x++)
			SetPixel(x, y, Color);
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	SetPixel
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void NFramework::CImage::SetPixel(int x, int y, ColorT Color)
{
	F_ASSERT(m_pData != 0x0 && x >= 0 && x < m_Width && y >= 0 && y < m_Height);

	int Index = m_BytesPerPixel * (y * m_Width + x);

	for (int i = 0; i < m_BytesPerPixel; i++)
	{
		m_pData[Index++] = Color & 0xFF;
		Color >>= 8;
	}
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	MakeColor
// Description: Construct a color with this image color format
//				Input is always 8-bit (0 - 255)
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
NFramework::CImage::ColorT NFramework::CImage::MakeColor(int r, int g, int b, int a)
{
	if (m_Format == FMT_RGB8 || m_Format == FMT_RGBA8)
		return (a<<24) | (b<<16) | (g<<8) | r;

	if (m_Format == FMT_R5G6B5)
	{
		F_BREAKPOINT(); // Implement me
		r >>= 3;
		g >>= 2;
		b >>= 2;
		return (b<<11) | (g<<5) | r;
	}

	if (m_Format == FMT_R5G5B5A1)
		F_BREAKPOINT(); // Implement me

	return r;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	IsOk
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
bool NFramework::CImage::IsOk() const
{
	return m_Width > 0 && m_Height > 0;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	SetRawData
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void NFramework::CImage::SetRawData(uint8 *pData)
{
	F_ASSERT(m_pData != 0x0 && pData != 0x0);
	MemCopy(m_pData, pData, m_Width * m_Height * m_BytesPerPixel);
}
