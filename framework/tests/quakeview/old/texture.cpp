// ----------------------------------------------------------------
// File: texture.cpp
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#include <foo/func/bitmap.h>
#include <foo/func/filestream.h>
#include <framework/math/math.h>
#include "texture.h"

// ----------------------------------------------------------------
// Name:		Load
// Description: None
// ----------------------------------------------------------------
bool CTexture::Load(const CString &Filename)
{
	NFoo::CImage Image;

	if (!Image.Load(NFoo::CFileReader(Filename.GetPointer())))
		return false;

	// BGR -> RGB
	uint32 Channels = Image.Format().Channels();

	if (((Channels >> 24) & 0xFF) == NFoo::CImage::EChannel_B && 
		((Channels >> 16) & 0xFF) == NFoo::CImage::EChannel_G &&
		((Channels >> 8) & 0xFF)  == NFoo::CImage::EChannel_R)
	{
		if (Image.Format().NumChannels() == 3)
		{
			NFoo::CImage::CFormat Format;
			Format.SetType(NFoo::CImage::EType_Channels);
			Format.SetChannels(NFoo::CImage::EColorSpace_RGB, NFoo::CImage::EChannel_R, NFoo::CImage::EChannel_G, NFoo::CImage::EChannel_B);
			Format.SetChannelDepths(8,8,8);

			Image.Convert(Format);
		}
		else if (Image.Format().NumChannels() == 4)
		{
			NFoo::CImage::CFormat Format;
			Format.SetType(NFoo::CImage::EType_Channels);
			Format.SetChannels(NFoo::CImage::EColorSpace_RGB, NFoo::CImage::EChannel_R, NFoo::CImage::EChannel_G, NFoo::CImage::EChannel_B, NFoo::CImage::EChannel_A);
			Format.SetChannelDepths(8,8,8,8);

			Image.Convert(Format);
		}
	}

	m_Width = Image.Format().Width();
	m_Height = Image.Format().Height();

	m_pData = new uint16 [m_Width * m_Height];
	uint16 *pData = m_pData;

	for (int y = 0; y < Image.Format().Height(); y++)
		for (int x = 0; x < Image.Format().Width(); x++)
		{
			// BBBBGGGGGRRRR
			uint32 r = Image.GetR(x,y) >> 3;
			uint32 g = Image.GetG(x,y) >> 2;
			uint32 b = Image.GetB(x,y) >> 3;

			*pData++ = (r << 11) | (g << 5) | b;
		}

	return true;
}

// ----------------------------------------------------------------
// Name:		GetColor
// Description: None
// ----------------------------------------------------------------
uint16 CTexture::GetColor(int x, int y)
{
	return *(m_pData + (y * m_Width + x));
}

// ----------------------------------------------------------------
// Name:		ReadBox
// Description: None
// ----------------------------------------------------------------
uint16 CTexture::ReadBox(const vec2 &p)
{
	int x = int(p.x * (m_Width - 1)) & (m_Width - 1);
	int y = int(p.y * (m_Height - 1)) & (m_Width - 1);

	return GetColor(x,y);
}

// ----------------------------------------------------------------
// Name:		Lerp16
// Description: Do linear interpolation between two 16 bit colors
// ----------------------------------------------------------------
inline uint16 CTexture::Lerp16(uint16 a, uint16 b, fp32 w)
{
	uint8 r0 = a & 0x1F;
	uint8 g0 = (a >> 5) & 0x3F;
	uint8 b0 = (a >> 11) & 0x1F;

	uint8 r1 = b & 0x1F;
	uint8 g1 = (b >> 5) & 0x3F;
	uint8 b1 = (b >> 11) & 0x1F;

	return	NMath::Lerp(r0,r1,w) |
			(NMath::Lerp(g0,g1,w) << 5) | 
			(NMath::Lerp(b0,b1,w) << 11);
}

// ----------------------------------------------------------------
// Name:		ReadBilinear
// Description: None
// ----------------------------------------------------------------
uint16 CTexture::ReadBilinear(const vec2 &p)
{
	fp32 fx = NMath::Abs(p.x - (int)p.x);
	fp32 fy = NMath::Abs(p.y - (int)p.y);

	fp32 x = fx * (m_Width - 1) + 0.5f;
	fp32 y = fy * (m_Height - 1) + 0.5f;

	int x0 = x;
	int y0 = y;

	fp32 wx = x - x0;
	fp32 wy = y - y0;

	int x1 = Min(x0 + 1, m_Width - 1) + 0.5f;
	int y1 = Min(y0 + 1, m_Height - 1) + 0.5f;

	uint32 col0 = GetColor(x0,y0);
	uint32 col1 = GetColor(x1,y0);
	uint32 col2 = GetColor(x0,y1);
	uint32 col3 = GetColor(x1,y1);

	return Lerp16(Lerp16(col0, col1, wx), Lerp16(col2, col3, wx), wy);
}
