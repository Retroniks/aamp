// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// File: image.cpp
//
// Copyright (C) Markus Buretorp
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

#include <sdk/stb_image/stb_image.c>
#include <framework/base/libc.h>
#include <framework/base/file.h>
#include <framework/base/hash.h>
#include <framework/base/string.h>
#include <framework/base/system.h>
#include <framework/base/stream.h>
#include <framework/render/color.h>
#include "image.h"

using namespace NFramework;

static int8 g_pFormatToBPP[NFramework::CImage::MAX_FORMATS] = { 0, 1, 3, 4 };

static int32 g_Hash_BMP = Hash32("bmp");
static int32 g_Hash_TGA = Hash32("tga");
static int32 g_Hash_PNG = Hash32("png");
static int32 g_Hash_JPG = Hash32("jpg");
static int32 g_Hash_JPEG = Hash32("jpeg");

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	CFilter
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
NFramework::CImage::CFilter::CFilter()
{
	FMemZero(m_pKernel, sizeof(m_pKernel));

	m_Scale = 1.0f;
	m_Offset = 0.0f;
	m_bRepeat = true;
}

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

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
// Function:	CImage
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
NFramework::CImage::CImage(const CImage &Image)
{
	*this = Image;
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
bool NFramework::CImage::Create(EFormat Format, int Width, int Height, void *pData)
{
	Destroy();

	F_ASSERT(Format >= 0 && Format < MAX_FORMATS);

	m_Width = Width;
	m_Height = Height;
	m_Format = Format;
	m_BytesPerPixel = g_pFormatToBPP[Format];

	int nBytes = m_Width * m_Height * m_BytesPerPixel;

	m_pData = FNew uint8 [nBytes];

	if (pData)
		FMemCopy(m_pData, pData, nBytes);

	return true;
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

	if (FormatHash == g_Hash_BMP || FormatHash == g_Hash_TGA || FormatHash == g_Hash_PNG || FormatHash == g_Hash_JPG || FormatHash == g_Hash_JPEG)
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
				FMemCopy(m_pData, pImageData, m_Width * m_Height * m_BytesPerPixel);

			stbi_image_free(pImageData);

			return bSuccess;
		}
	}

	return false;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	Load
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
bool NFramework::CImage::Load(const char *pFilename)
{
	CBlockFileReader Reader(pFilename);
	return Load(Reader);
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	Save
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
bool NFramework::CImage::Save(const char *pFilename) const
{
	CString Filename = pFilename;

	if (Filename.GetLowerCase().Find(".tga") != -1)
	{
		int StbiFmt;
		switch (m_Format)
		{
			case FMT_GREY8:	StbiFmt = STBI_grey; break;
			case FMT_RGB8:	StbiFmt = STBI_rgb; break;
			case FMT_RGBA8:	StbiFmt = STBI_rgb_alpha; break;
			default: return false;
		}

		return stbi_write_tga(pFilename, m_Width, m_Height, StbiFmt, m_pData) != 0;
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
	FMemZero(m_pData, m_Width*m_Height*m_BytesPerPixel);
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	ClearToColor
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void NFramework::CImage::ClearToColor(const CColor &Color)
{
	for (int y = 0; y < m_Height; y++)
		for (int x = 0; x < m_Width; x++)
			SetPixel(x, y, Color);
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	Blit
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void NFramework::CImage::Blit(CImage &rDstImage, const ivec2 &SrcPos, const ivec2 &DstPos, const ivec2 &Size)
{
	F_ASSERT(m_Format == rDstImage.m_Format);
	F_ASSERT(SrcPos.x >= 0 && SrcPos.x+Size.x <= m_Width && SrcPos.y >= 0 && SrcPos.y+Size.y <= m_Height);
	F_ASSERT(DstPos.x >= 0 && DstPos.x+Size.x <= rDstImage.m_Width && DstPos.y >= 0 && DstPos.y+Size.y <= rDstImage.m_Height);
	F_ASSERT(Size.x > 0 && Size.y > 0);

	int ScanlineSize = Size.x * m_BytesPerPixel;
	int SrcWidth = m_Width;
	int DstWidth = rDstImage.m_Width;
	int SrcY = SrcPos.y;
	int DstY = DstPos.y;

	for (int y = Size.y; --y; SrcY++, DstY++)
	{
		void *pSrc = m_pData + SrcY*SrcWidth + SrcPos.x;
		void *pDst = rDstImage.m_pData + DstY*DstWidth + DstPos.x;
		FMemCopy(pDst, pSrc, ScanlineSize);
	}
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	BlitSafe
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void NFramework::CImage::BlitSafe(CImage &rDstImage, const ivec2 &SrcPos, const ivec2 &DstPos, const ivec2 &Size)
{
	if (Size.x <= 0 || Size.y <= 0)
		return;

	CColor Color;

	for (int y = 0; y < Size.y; y++)
	{
		for (int x = 0; x < Size.x; x++)
		{
			Color = GetPixelSafe(SrcPos.x+x, SrcPos.y+y);
			rDstImage.SetPixelSafe(DstPos.x+x, DstPos.y+y, Color);
		}
	}
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	SetPixel
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void NFramework::CImage::SetPixel(int x, int y, const CColor &Color)
{
	F_ASSERT(m_pData != 0x0 && x >= 0 && x < m_Width && y >= 0 && y < m_Height);

	uint8 *pDest = m_pData + m_BytesPerPixel * (y * m_Width + x);

	if (m_Format == FMT_GREY8)
	{
		*pDest = Color.GetRi();
	}
	else if (m_Format == FMT_RGB8)
	{
		*pDest++ = Color.GetRi();
		*pDest++ = Color.GetGi();
		*pDest = Color.GetBi();
	}
	else if (m_Format == FMT_RGBA8)
	{
		*pDest++ = Color.GetRi();
		*pDest++ = Color.GetGi();
		*pDest++ = Color.GetBi();
		*pDest = Color.GetAi();
	}
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	SetPixelSafe
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void NFramework::CImage::SetPixelSafe(int x, int y, const CColor &Color)
{
	if (x >= 0 && x < m_Width && y >= 0 && y < m_Height)
	{
		CColor ColorSat = Color;
		ColorSat.Saturate();

		SetPixel(x, y, ColorSat);
	}
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	GetPixel
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
CColor NFramework::CImage::GetPixel(int x, int y) const
{
	F_ASSERT(m_pData != 0x0 && x >= 0 && x < m_Width && y >= 0 && y < m_Height);

	CColor Color;
	uint8 *pSrc = m_pData + m_BytesPerPixel * (y * m_Width + x);

	if (m_Format == FMT_GREY8)
	{
		Color.SetRi(*pSrc);
		Color.SetGi(*pSrc);
		Color.SetBi(*pSrc);
		Color.SetAi(255);
	}
	else if (m_Format == FMT_RGB8)
	{
		Color.SetRi(*pSrc++);
		Color.SetGi(*pSrc++);
		Color.SetBi(*pSrc);
		Color.SetAi(255);
	}
	else if (m_Format == FMT_RGBA8)
	{
		Color.SetRi(*pSrc++);
		Color.SetGi(*pSrc++);
		Color.SetBi(*pSrc++);
		Color.SetAi(*pSrc);
	}

	return Color;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	GetPixelSafe
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
NFramework::CColor NFramework::CImage::GetPixelSafe(int x, int y) const
{
	if (x >= 0 && x < m_Width && y >= 0 && y < m_Height)
		return GetPixel(x, y);

	return COLOR_BLACK;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	IsValid
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
bool NFramework::CImage::IsValid() const
{
	return m_Width > 0 && m_Height > 0 && m_pData != 0x0;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	SetRawData
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void NFramework::CImage::SetRawData(uint8 *pData)
{
	F_ASSERT(m_pData != 0x0 && pData != 0x0);
	FMemCopy(m_pData, pData, m_Width * m_Height * m_BytesPerPixel);
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	GenerateMipMap
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void NFramework::CImage::GenerateMipMap(CImage &rDest, int MipLevel)
{
	const fp32 Gamma = 2.2f;

	if (m_Width <= 1 && m_Height <= 1)
	{
		rDest = *this;
		return;
	}

	int MipScale = 1 << MipLevel;
	int MipWidth = Max(1, m_Width/MipScale);
	int MipHeight = Max(1, m_Height/MipScale);

	rDest.Create(m_Format, MipWidth, MipHeight);

	CColor Color;
	CColor Color2;

	for (int y = 0; y < MipHeight; y++)
	{
		for (int x = 0; x < MipWidth; x++)
		{
			Color.SetBlack();

			// Simple box filter in linear color space
			for (int u = 0; u < MipScale; u++)
				for (int v = 0; v < MipScale; v++)
				{
					Color2 = GetPixel(x*MipScale+u, y*MipScale+v);
					Color2.GammaCorrect(Gamma);
					Color += Color2;
				}

			Color *= 1.0f / (MipScale*MipScale);
			Color.GammaCorrect(1.0f/Gamma);

			rDest.SetPixel(x, y, Color);
		}
	}
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	operator =
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void NFramework::CImage::operator = (const CImage &Image)
{
	Destroy();
	Create(Image.GetFormat(), Image.GetWidth(), Image.GetHeight());

	FMemCopy(m_pData, Image.GetDataPtr(), Image.GetDataSize());
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	GenerateNormalMap
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void NFramework::CImage::GenerateNormalMap(CImage &rDest, fp32 Slope)
{
	CFilter dx,dy;

	dx[0][0] = -1; dx[0][2] = 1;
	dx[1][0] = -2; dx[1][2] = 2;
	dx[2][0] = -1; dx[2][2] = 1;

	dy[0][0] = -1; dy[2][0] = 1;
	dy[0][1] = -2; dy[2][1] = 2;
	dy[0][2] = -1; dy[2][2] = 1;

	rDest.Create(FMT_RGBA8, m_Width, m_Height);

	for (int y = 0; y < m_Height; y++)
	{
		for (int x = 0; x < m_Width; x++)
		{
			vec3 v(0,0,0);

			for (int32 i = 0; i < 3; i++)
				for (int32 j = 0; j < 3; j++)
				{
					int32 nx = x + i - 1;
					int32 ny = y + j - 1;

					RepeatPosition(nx, ny);

					v.x += (fp32)GetPixel(nx, ny).GetRi() * dx[j][i];
					v.y += (fp32)GetPixel(nx, ny).GetRi() * dy[j][i];
				}

			v.z = Slope;
			v.Normalize();

			v += vec3(1.0f);
			v *= 0.5f;

			rDest.SetPixel(x, y, CColor(v[0], v[1], v[2], 0.0f));
		}
	}
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	RepeatPosition
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void CImage::RepeatPosition(int &rX, int &rY)
{
	if (rX >= m_Width)
		rX -= m_Width;
	else if (rX < 0)
		rX += m_Width;

	if (rY >= m_Height)
		rY -= m_Height;
	else if (rY < 0)
		rY += m_Height;
}
