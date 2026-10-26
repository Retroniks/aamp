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

static constexpr uint32 BITMAP_TEXTURE_FORMAT_IDENTIFIER = FHash32("TRAYTEX2");

// ----------------------------------------------------------------
// Struct:		FBitmapTextureHeader
// Description:	N/A
// ----------------------------------------------------------------
struct FBitmapTextureHeader
{
	FBitmapTextureHeader() : m_Identifier(BITMAP_TEXTURE_FORMAT_IDENTIFIER) { }

	friend FReader& operator >> (FReader& s, FBitmapTextureHeader& h)
	{
		return s >> h.m_Identifier >> h.m_Format >> h.m_Width >> h.m_Height >> h.m_nMips;
	}
	friend FWriter& operator << (FWriter& s, const FBitmapTextureHeader& h)
	{
		return s << h.m_Identifier << h.m_Format << h.m_Width << h.m_Height << h.m_nMips;
	}

	uint32 m_Identifier;
	uint8 m_Format = FBitmap::FMT_UNASSIGNED;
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

	F_ASSERT(Header.m_Identifier == BITMAP_TEXTURE_FORMAT_IDENTIFIER);
	F_ASSERT(Header.m_nMips > 0);
	F_ASSERT(Header.m_Format == FBitmap::FMT_RGBA8_LINEAR || Header.m_Format == FBitmap::FMT_RGBA8_SRGB);

	rTexture.m_Mips.Clear();
	rTexture.m_Mips.Reserve(Header.m_nMips);

	for (int iMip = 0; iMip < Header.m_nMips; iMip++)
	{
		const int Width = FMax(1, int(Header.m_Width) >> iMip);
		const int Height = FMax(1, int(Header.m_Height) >> iMip);

		FBitmap Bitmap;
		Bitmap.Create(FBitmap::LFormat(Header.m_Format), Width, Height);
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
	Header.m_Format = uint8(BaseBitmap.GetFormat());
	Header.m_Width = uint16(BaseBitmap.GetWidth());
	Header.m_Height = uint16(BaseBitmap.GetHeight());
	Header.m_nMips = uint16(Texture.m_Mips.GetNum());

	rStream << Header;

	for (int iMip = 0; iMip < Texture.m_Mips.GetNum(); iMip++)
	{
		const FBitmap& Bitmap = Texture.m_Mips[iMip];
		F_ASSERT(Bitmap.GetFormat() == BaseBitmap.GetFormat());
		F_ASSERT(Bitmap.GetFormat() == FBitmap::FMT_RGBA8_LINEAR || Bitmap.GetFormat() == FBitmap::FMT_RGBA8_SRGB);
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
	FArray<FBitmap> GeneratedMips;
	if (!FBitmapTools::GenerateMipmapChain(m_Mips[0], GeneratedMips, FBitmapTools::LMipFilter::BOX))
		return;

	m_Mips.Reserve(m_Mips.GetNum() + GeneratedMips.GetNum());
	for (int iMip = 0; iMip < GeneratedMips.GetNum(); iMip++)
		m_Mips.PushBack(FMove(GeneratedMips[iMip]));
}
