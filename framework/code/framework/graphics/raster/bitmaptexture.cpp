// ----------------------------------------------------------------
// File: bitmaptexture.cpp
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#include <framework/base/hash/hash.h>
#include <framework/base/io/stream.h>
#include <framework/base/math/math.h>
#include <framework/graphics/raster/bitmaptools.h>
#include "bitmaptexture.h"

const uint32 F_BITMAP_TEXTURE_FORMAT_IDENTIFIER = FHash32("TRAYTEX");

// ----------------------------------------------------------------
// Struct:		FBitmapTextureHeader
// Description:	N/A
// ----------------------------------------------------------------
struct FBitmapTextureHeader
{
	FBitmapTextureHeader() : m_Identifier(F_BITMAP_TEXTURE_FORMAT_IDENTIFIER) { }

	friend FReader& operator >> (FReader& s, FBitmapTextureHeader& h)
	{
		return s >> h.m_Identifier >> h.m_Width >> h.m_Height >> h.m_nMips;
	}
	friend FWriter& operator << (FWriter& s, const FBitmapTextureHeader& h)
	{
		return s << h.m_Identifier << h.m_Width << h.m_Height << h.m_nMips;
	}

	uint32 m_Identifier;
	uint16 m_Width = 0;
	uint16 m_Height = 0;
	uint16 m_nMips = 0;
};

// ----------------------------------------------------------------
// Function:	Build
// Description:	N/A
// ----------------------------------------------------------------
void FBitmapTexture::Build(const FBitmap& Bitmap)
{
	m_Mips.Clear();
	m_Mips.PushBack(Bitmap);
	GenerateMips();
}

// ----------------------------------------------------------------
// Function:	operator >>
// Description:	Deserialize bitmap texture
// ----------------------------------------------------------------
FReader& operator >> (FReader& rStream, FBitmapTexture& rTexture)
{
	FBitmapTextureHeader Header;
	rStream >> Header;

	F_ASSERT(Header.m_Identifier == F_BITMAP_TEXTURE_FORMAT_IDENTIFIER);
	F_ASSERT(Header.m_nMips > 0);

	rTexture.m_Mips.Clear();
	rTexture.m_Mips.Reserve(Header.m_nMips);

	for (int iMip = 0; iMip < Header.m_nMips; iMip++)
	{
		const int Width = FMax(1, int(Header.m_Width) >> iMip);
		const int Height = FMax(1, int(Header.m_Height) >> iMip);

		FBitmap Bitmap;
		Bitmap.Create(FBitmap::FMT_RGBA8, Width, Height);
		rStream.Read(Bitmap.GetDataPtr(), Bitmap.GetDataSize());

		rTexture.m_Mips.PushBack(FMove(Bitmap));
	}

	return rStream;
}

// ----------------------------------------------------------------
// Function:	operator <<
// Description:	Serialize bitmap texture
// ----------------------------------------------------------------
FWriter& operator << (FWriter& rStream, const FBitmapTexture& Texture)
{
	const FBitmap& BaseBitmap = Texture.m_Mips[0];

	FBitmapTextureHeader Header;
	Header.m_Width = uint16(BaseBitmap.GetWidth());
	Header.m_Height = uint16(BaseBitmap.GetHeight());
	Header.m_nMips = uint16(Texture.m_Mips.GetNum());

	rStream << Header;

	for (int iMip = 0; iMip < Texture.m_Mips.GetNum(); iMip++)
	{
		const FBitmap& Bitmap = Texture.m_Mips[iMip];
		F_ASSERT(Bitmap.GetFormat() == FBitmap::FMT_RGBA8);
		F_ASSERT(Bitmap.GetWidth() == FMax(1, int(Header.m_Width) >> iMip));
		F_ASSERT(Bitmap.GetHeight() == FMax(1, int(Header.m_Height) >> iMip));
		rStream.Write(Bitmap.GetDataPtr(), Bitmap.GetDataSize());
	}

	return rStream;
}

// ----------------------------------------------------------------
// Function:	GenerateMips
// Description:	N/A
// ----------------------------------------------------------------
void FBitmapTexture::GenerateMips()
{
	while (m_Mips.GetLast().GetWidth() > 1 || m_Mips.GetLast().GetHeight() > 1)
	{
		FBitmap Mip;
		FBitmapTools::GenerateMipmap(m_Mips.GetLast(), Mip, 1, FBitmapTools::LMipFilter::BOX);
		m_Mips.PushBack(FMove(Mip));
	}
}
