// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// File: image.cpp
//
// Copyright (C) Markus Buretorp
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

#include <sdk/stb_image/stb_image.c>
#include <framework/base/libc.h>
#include <framework/base/io/file.h>
#include <framework/base/hash.h>
#include <framework/base/adt/string.h>
#include <framework/base/io/stream.h>
#include <framework/render/color.h>
#include "image.h"

static int8 g_pFormatToBPP[FImage::MAX_FORMATS] = { 0, 1, 3, 4 };

static uint32 g_Hash_BMP = FHash32("bmp");
static uint32 g_Hash_TGA = FHash32("tga");
static uint32 g_Hash_PNG = FHash32("png");
static uint32 g_Hash_JPG = FHash32("jpg");
static uint32 g_Hash_JPEG = FHash32("jpeg");

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	LFilter
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
FImage::LFilter::LFilter()
{
	FMemZero(m_pKernel, sizeof(m_pKernel));

	m_Scale = 1.0f;
	m_Offset = 0.0f;
	m_bRepeat = true;
}

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	FImage
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
FImage::FImage()
{
	m_Width = m_Height = 0;
	m_BytesPerPixel = 0;
	m_Format = FMT_UNASSIGNED;
	m_pData = 0x0;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	FImage
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
FImage::FImage(const FImage& Image)
{
	*this = Image;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	~FImage
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
FImage::~FImage()
{
	Destroy();
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	Create
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
bool FImage::Create(EFormat Format, int Width, int Height, void* pData)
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
bool FImage::Load(FInputStream& rStream)
{
	if (!rStream.IsReady())
		return false;

	uint32 FormatHash = rStream.GetFormatHash();

	if (FormatHash == g_Hash_BMP || FormatHash == g_Hash_TGA || FormatHash == g_Hash_PNG || FormatHash == g_Hash_JPG || FormatHash == g_Hash_JPEG)
	{
		int Width, Height, BytesPerPixel;
		int Size = int(rStream.GetSize() - rStream.GetPosition());
		FFixedArray<uint8> Data(Size);

		rStream.Read(Data.GetPtr(), Size);

		uint8* pImageData = stbi_load_from_memory(Data.GetPtr(), Size, &Width, &Height, &BytesPerPixel, STBI_default);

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
bool FImage::Load(const FString& Filename)
{
	FBlockFileReader Reader(Filename);
	return Load(Reader);
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	Save
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
bool FImage::Save(const FString& Filename) const
{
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

		return stbi_write_tga(Filename.GetPtr(), m_Width, m_Height, StbiFmt, m_pData) != 0;
	}

	return false;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	Destroy
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void FImage::Destroy()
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
void FImage::ClearToBlack()
{
	FMemZero(m_pData, m_Width*m_Height*m_BytesPerPixel);
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	ClearToColor
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void FImage::ClearToColor(const FColor& Color)
{
	for (int y = 0; y < m_Height; y++)
		for (int x = 0; x < m_Width; x++)
			SetPixel(x, y, Color);
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	Blit
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void FImage::Blit(FImage& rDstImage, const ivec2& SrcPos, const ivec2& DstPos, const ivec2& Size)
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
		void* pSrc = m_pData + SrcY*SrcWidth + SrcPos.x;
		void* pDst = rDstImage.m_pData + DstY*DstWidth + DstPos.x;
		FMemCopy(pDst, pSrc, ScanlineSize);
	}
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	BlitSafe
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void FImage::BlitSafe(FImage& rDstImage, const ivec2& SrcPos, const ivec2& DstPos, const ivec2& Size)
{
	if (Size.x <= 0 || Size.y <= 0)
		return;

	FColor Color;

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
void FImage::SetPixel(int x, int y, const FColor& Color)
{
	F_ASSERT(m_pData != 0x0 && x >= 0 && x < m_Width && y >= 0 && y < m_Height);

	uint8* pDest = m_pData + m_BytesPerPixel * (y * m_Width + x);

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
void FImage::SetPixelSafe(int x, int y, const FColor& Color)
{
	if (x >= 0 && x < m_Width && y >= 0 && y < m_Height)
	{
		FColor ColorSat = Color;
		ColorSat.Saturate();

		SetPixel(x, y, ColorSat);
	}
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	SetPixel8
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void FImage::SetPixel8(int x, int y, uint8 Color)
{
	F_ASSERT(m_pData != 0x0 && x >= 0 && x < m_Width && y >= 0 && y < m_Height);

	uint8* pDest = m_pData + m_BytesPerPixel * (y * m_Width + x);
	*pDest = Color;
}


// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	SetPixel8Safe
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void FImage::SetPixel8Safe(int x, int y, uint8 Color)
{
	if (x >= 0 && x < m_Width && y >= 0 && y < m_Height)
		SetPixel8(x, y, Color);
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	GetPixel
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
FColor FImage::GetPixel(int x, int y) const
{
	F_ASSERT(m_pData != 0x0 && x >= 0 && x < m_Width && y >= 0 && y < m_Height);

	FColor Color;
	uint8* pSrc = m_pData + m_BytesPerPixel * (y * m_Width + x);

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
// Function:	GetPixel8
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
uint8 FImage::GetPixel8(int x, int y) const
{
	F_ASSERT(m_pData != 0x0 && x >= 0 && x < m_Width && y >= 0 && y < m_Height);
	F_ASSERT(m_Format == FMT_GREY8);

	uint8* pSrc = m_pData + m_BytesPerPixel * (y * m_Width + x);
	return *pSrc;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	GetPixelSafe
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
FColor FImage::GetPixelSafe(int x, int y) const
{
	if (x >= 0 && x < m_Width && y >= 0 && y < m_Height)
		return GetPixel(x, y);

	return F_COLOR_BLACK;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	IsValid
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
bool FImage::IsValid() const
{
	return m_Width > 0 && m_Height > 0 && m_pData != 0x0;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	SetRawData
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void FImage::SetRawData(uint8* pData)
{
	F_ASSERT(m_pData != 0x0 && pData != 0x0);
	FMemCopy(m_pData, pData, m_Width * m_Height * m_BytesPerPixel);
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	GenerateMipMap
// Description: Simple box filter in linear color space
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void FImage::GenerateMipMap(FImage& rDest, int MipLevel)
{
	const fp32 Gamma = 2.2f;

	if (m_Width <= 1 && m_Height <= 1)
	{
		rDest = *this;
		return;
	}

	int MipWidth = FMax(1, m_Width >> MipLevel);
	int MipHeight = FMax(1, m_Height >> MipLevel);
	int KernelW = m_Width / MipWidth;
	int KernelH = m_Height / MipHeight;
	fp32 Weight = 1.0f / (KernelW*KernelH);

	rDest.Create(m_Format, MipWidth, MipHeight);

	FColor Color;
	FColor Color2;

	for (int y = 0; y < MipHeight; y++)
	{
		for (int x = 0; x < MipWidth; x++)
		{
			Color.SetBlack();

			for (int u = 0; u < KernelW; u++)
				for (int v = 0; v < KernelH; v++)
				{
					Color2 = GetPixel(x*KernelW+u, y*KernelH+v);
					Color2.GammaCorrection(Gamma);
					Color += Color2;
				}

			Color *= Weight;
			Color.GammaCorrection(1.0f / Gamma);

			rDest.SetPixel(x, y, Color);
		}
	}
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	operator =
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void FImage::operator = (const FImage& Image)
{
	Destroy();
	Create(Image.GetFormat(), Image.GetWidth(), Image.GetHeight());

	FMemCopy(m_pData, Image.GetDataPtr(), Image.GetDataSize());
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	GenerateNormalMap
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void FImage::GenerateNormalMap(FImage& rDest, fp32 Slope)
{
	LFilter dx,dy;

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

			rDest.SetPixel(x, y, FColor(v[0], v[1], v[2], 0.0f));
		}
	}
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	RepeatPosition
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void FImage::RepeatPosition(int& rX, int& rY)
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
