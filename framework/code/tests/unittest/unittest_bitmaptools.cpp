// ----------------------------------------------------------------
// File: unittest_bitmaptools.cpp
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#include <framework/graphics/raster/bitmap.h>
#include <framework/graphics/raster/bitmaptools.h>
#include "unittest.h"

// ----------------------------------------------------------------
// Function:	TestFBitmapTools_ApplyFilter_Identity
// Description:	A kernel with only the center tap set must leave the bitmap unchanged
// ----------------------------------------------------------------
static int TestFBitmapTools_ApplyFilter_Identity()
{
	FBitmap Src;
	Src.Create(FBitmap::FMT_RGBA8_LINEAR, 2, 2);
	Src.SetPixel(0, 0, FColor32Linear(uint8(10), uint8(20), uint8(30), uint8(255)));
	Src.SetPixel(1, 0, FColor32Linear(uint8(40), uint8(50), uint8(60), uint8(255)));
	Src.SetPixel(0, 1, FColor32Linear(uint8(70), uint8(80), uint8(90), uint8(255)));
	Src.SetPixel(1, 1, FColor32Linear(uint8(100), uint8(110), uint8(120), uint8(255)));

	FBitmapTools::LFilter Filter;
	Filter[1][1] = 1.0f;

	FBitmap Dest;
	FBitmapTools::ApplyFilter(Src, Filter, Dest);

	if (Dest.GetPixel<FColor32Linear>(0, 0) != Src.GetPixel<FColor32Linear>(0, 0))
		return __LINE__;
	if (Dest.GetPixel<FColor32Linear>(1, 0) != Src.GetPixel<FColor32Linear>(1, 0))
		return __LINE__;
	if (Dest.GetPixel<FColor32Linear>(0, 1) != Src.GetPixel<FColor32Linear>(0, 1))
		return __LINE__;
	if (Dest.GetPixel<FColor32Linear>(1, 1) != Src.GetPixel<FColor32Linear>(1, 1))
		return __LINE__;

	return 0;
}

// ----------------------------------------------------------------
// Function:	TestFBitmapTools_ApplyFilter_Shift
// Description:	A single off-center tap shifts the sampled neighbor, exercising both
//				clamp-to-edge and wrap-around addressing
// ----------------------------------------------------------------
static int TestFBitmapTools_ApplyFilter_Shift()
{
	FBitmap Src;
	Src.Create(FBitmap::FMT_RGBA8_LINEAR, 3, 1);
	Src.SetPixel(0, 0, FColor32Linear(uint8(10), uint8(0), uint8(0), uint8(255)));
	Src.SetPixel(1, 0, FColor32Linear(uint8(20), uint8(0), uint8(0), uint8(255)));
	Src.SetPixel(2, 0, FColor32Linear(uint8(30), uint8(0), uint8(0), uint8(255)));

	// Filter[j][i] samples the neighbor at (x + i - 1, y + j - 1) so [1][2] shifts +1 in x
	FBitmapTools::LFilter Filter;
	Filter[1][2] = 1.0f;

	// Clamp-to-edge repeats the rightmost pixel past the border
	Filter.SetRepeat(false);
	FBitmap DestClamp;
	FBitmapTools::ApplyFilter(Src, Filter, DestClamp);
	if (DestClamp.GetPixel<FColor32Linear>(0, 0) != Src.GetPixel<FColor32Linear>(1, 0))
		return __LINE__;
	if (DestClamp.GetPixel<FColor32Linear>(1, 0) != Src.GetPixel<FColor32Linear>(2, 0))
		return __LINE__;
	if (DestClamp.GetPixel<FColor32Linear>(2, 0) != Src.GetPixel<FColor32Linear>(2, 0))
		return __LINE__;

	// Wrap-around maps the rightmost pixel's +1 neighbor back to the first pixel
	Filter.SetRepeat(true);
	FBitmap DestRepeat;
	FBitmapTools::ApplyFilter(Src, Filter, DestRepeat);
	if (DestRepeat.GetPixel<FColor32Linear>(0, 0) != Src.GetPixel<FColor32Linear>(1, 0))
		return __LINE__;
	if (DestRepeat.GetPixel<FColor32Linear>(1, 0) != Src.GetPixel<FColor32Linear>(2, 0))
		return __LINE__;
	if (DestRepeat.GetPixel<FColor32Linear>(2, 0) != Src.GetPixel<FColor32Linear>(0, 0))
		return __LINE__;

	return 0;
}

// ----------------------------------------------------------------
// Function:	TestFBitmapTools_ApplyFilter_UniformBoxBlur
// Description:	Averaging a uniform-color bitmap must reproduce the same color,
//				and the in-place overload must match the two-bitmap overload
// ----------------------------------------------------------------
static int TestFBitmapTools_ApplyFilter_UniformBoxBlur()
{
	FBitmap Src;
	Src.Create(FBitmap::FMT_RGBA8_LINEAR, 4, 4);
	Src.ClearToColor(FColor32Linear(uint8(100), uint8(150), uint8(200), uint8(255)));

	FBitmapTools::LFilter Filter;
	for (int y = 0; y < 3; y++)
		for (int x = 0; x < 3; x++)
			Filter[y][x] = 1.0f;
	Filter.SetScale(9.0f);
	Filter.SetRepeat(true);

	FBitmap Dest;
	FBitmapTools::ApplyFilter(Src, Filter, Dest);

	for (int y = 0; y < 4; y++)
	{
		for (int x = 0; x < 4; x++)
		{
			if (Dest.GetPixel<FColor32Linear>(x, y) != Src.GetPixel<FColor32Linear>(x, y))
				return __LINE__;
		}
	}

	FBitmap InPlace = Src;
	FBitmapTools::ApplyFilter(InPlace, Filter);
	if (InPlace.GetPixel<FColor32Linear>(2, 2) != Dest.GetPixel<FColor32Linear>(2, 2))
		return __LINE__;

	return 0;
}

// ----------------------------------------------------------------
// Function:	TestFBitmapTools_GenerateNormalMap_Flat
// Description:	A flat height field has zero gradient everywhere, so the normal must point straight up
// ----------------------------------------------------------------
static int TestFBitmapTools_GenerateNormalMap_Flat()
{
	FBitmap Src;
	Src.Create(FBitmap::FMT_RGBA8_LINEAR, 5, 5);
	Src.ClearToColor(FColor32Linear(uint8(128), uint8(0), uint8(0), uint8(255)));

	FBitmap Dest;
	FBitmapTools::GenerateNormalMap(Src, Dest);

	// vec3(0,0,1) remapped to 0..1 is (0.5, 0.5, 1.0) and truncated to bytes is (127, 127, 255)
	const FColor32Linear Expected(uint8(127), uint8(127), uint8(255), uint8(0));

	for (int y = 0; y < 5; y++)
	{
		for (int x = 0; x < 5; x++)
		{
			if (Dest.GetPixel<FColor32Linear>(x, y) != Expected)
				return __LINE__;
		}
	}

	return 0;
}

// ----------------------------------------------------------------
// Function:	TestFBitmapTools_GenerateNormalMap_Gradient
// Description:	Hand-computed Sobel gradient at an interior pixel, checked within a 1-byte tolerance for rounding
// ----------------------------------------------------------------
static int TestFBitmapTools_GenerateNormalMap_Gradient()
{
	FBitmap Src;
	Src.Create(FBitmap::FMT_RGBA8_LINEAR, 5, 5);
	Src.ClearToColor(FColor32Linear(uint8(0), uint8(0), uint8(0), uint8(255)));

	Src.SetPixel(1, 1, FColor32Linear(uint8(10), uint8(0), uint8(0), uint8(255)));
	Src.SetPixel(2, 1, FColor32Linear(uint8(20), uint8(0), uint8(0), uint8(255)));
	Src.SetPixel(3, 1, FColor32Linear(uint8(30), uint8(0), uint8(0), uint8(255)));
	Src.SetPixel(1, 2, FColor32Linear(uint8(40), uint8(0), uint8(0), uint8(255)));
	Src.SetPixel(3, 2, FColor32Linear(uint8(50), uint8(0), uint8(0), uint8(255)));
	Src.SetPixel(1, 3, FColor32Linear(uint8(60), uint8(0), uint8(0), uint8(255)));
	Src.SetPixel(2, 3, FColor32Linear(uint8(70), uint8(0), uint8(0), uint8(255)));
	Src.SetPixel(3, 3, FColor32Linear(uint8(80), uint8(0), uint8(0), uint8(255)));

	FBitmap Dest;
	FBitmapTools::GenerateNormalMap(Src, Dest);

	// gx = tr+2mr+br - tl-2ml-bl = 30+100+80 - 10-80-60 = 60
	// gy = bl+2bc+br - tl-2tc-tr = 60+140+80 - 10-40-30 = 200
	// vec3(60,200,255) normalized and remapped to 0..1 then to bytes
	const vec3 Gradient = vec3::Normalize(vec3(60.0f, 200.0f, 255.0f));
	const vec3 Remapped = (Gradient + vec3(1.0f)) * 0.5f;
	const FColor32Linear Expected(Remapped.x, Remapped.y, Remapped.z, 0.0f);
	const FColor32Linear Actual = Dest.GetPixel<FColor32Linear>(2, 2);

	const int Tolerance = 1;
	if (FMath::Abs(int(Actual.GetRedI8()) - int(Expected.GetRedI8())) > Tolerance)
		return __LINE__;
	if (FMath::Abs(int(Actual.GetGreenI8()) - int(Expected.GetGreenI8())) > Tolerance)
		return __LINE__;
	if (FMath::Abs(int(Actual.GetBlueI8()) - int(Expected.GetBlueI8())) > Tolerance)
		return __LINE__;

	return 0;
}

// ----------------------------------------------------------------
// Function:	TestFBitmapTools_BitmapFloatFormats
// Description:	R32F and RGBA32F must preserve float pixel values
// ----------------------------------------------------------------
static int TestFBitmapTools_BitmapFloatFormats()
{
	FBitmap R;
	R.Create(FBitmap::FMT_R32F_LINEAR, 2, 1);
	R.SetPixel(0, 0, FColor128Linear(2.0f, 3.0f, 4.0f, 5.0f));
	R.SetPixel(1, 0, FColor128Linear(0.25f, 0.5f, 0.75f, 1.0f));

	if (R.GetBytesPerPixel() != 4)
		return __LINE__;
	if (FMath::Abs(R.GetPixel<FColor128Linear>(0, 0).GetRedF32() - 2.0f) > 0.0001f)
		return __LINE__;
	if (FMath::Abs(R.GetPixel<FColor128Linear>(0, 0).GetGreenF32() - 2.0f) > 0.0001f)
		return __LINE__;

	FBitmap RGBA;
	RGBA.Create(FBitmap::FMT_RGBA32F_LINEAR, 1, 1);
	RGBA.SetPixel(0, 0, FColor128Linear(1.25f, 2.5f, 3.75f, 0.5f));

	if (RGBA.GetBytesPerPixel() != 16)
		return __LINE__;

	const FColor128Linear Pixel = RGBA.GetPixel<FColor128Linear>(0, 0);
	if (FMath::Abs(Pixel.GetRedF32() - 1.25f) > 0.0001f)
		return __LINE__;
	if (FMath::Abs(Pixel.GetGreenF32() - 2.5f) > 0.0001f)
		return __LINE__;
	if (FMath::Abs(Pixel.GetBlueF32() - 3.75f) > 0.0001f)
		return __LINE__;
	if (FMath::Abs(Pixel.GetAlphaF32() - 0.5f) > 0.0001f)
		return __LINE__;

	return 0;
}

// ----------------------------------------------------------------
// Function:	TestFBitmap_Convert
// Description:	N/A
// ----------------------------------------------------------------
static int TestFBitmap_Convert()
{
	FBitmap SRGB;
	SRGB.Create(FBitmap::FMT_RGBA8_SRGB, 1, 1);
	const FColor32 SRGBColor(uint8(128), uint8(64), uint8(32), uint8(192));
	SRGB.SetPixel(0, 0, SRGBColor);

	FBitmap Linear;
	if (!SRGB.Convert(FBitmap::FMT_RGBA8_LINEAR, Linear))
		return __LINE__;
	if (Linear.GetPixel<FColor32Linear>(0, 0) != FColorTransfer::ToLinear8(FColorTransfer::ToLinear(SRGBColor)))
		return __LINE__;

	FBitmap SRGBRoundTrip;
	if (!Linear.Convert(FBitmap::FMT_RGBA8_SRGB, SRGBRoundTrip))
		return __LINE__;
	if (SRGBRoundTrip.GetPixel(0, 0) != FColorTransfer::ToSRGB8(FColorTransfer::ToLinear(Linear.GetPixel<FColor32Linear>(0, 0))))
		return __LINE__;

	FBitmap FloatSource;
	FloatSource.Create(FBitmap::FMT_RGBA32F_LINEAR, 1, 1);
	FloatSource.SetPixel(0, 0, FColor128Linear(2.0f, 0.5f, 0.25f, 0.75f));
	const FBitmap::LFormat aTargetFormats[] =
	{
		FBitmap::FMT_R8_LINEAR,
		FBitmap::FMT_RGB8_LINEAR,
		FBitmap::FMT_RGBA8_LINEAR,
		FBitmap::FMT_RGB8_SRGB,
		FBitmap::FMT_RGBA8_SRGB,
		FBitmap::FMT_R32F_LINEAR,
		FBitmap::FMT_RGB32F_LINEAR,
		FBitmap::FMT_RGBA32F_LINEAR,
	};

	for (FBitmap::LFormat Format : aTargetFormats)
	{
		FBitmap Converted;
		if (!FloatSource.Convert(Format, Converted) || Converted.GetFormat() != Format || Converted.GetDimensions() != FloatSource.GetDimensions())
			return __LINE__;
	}

	FBitmap HDR;
	if (!FloatSource.Convert(FBitmap::FMT_RGB32F_LINEAR, HDR))
		return __LINE__;
	const FColor128Linear HDRPixel = HDR.GetPixel<FColor128Linear>(0, 0);
	if (FMath::Abs(HDRPixel.GetRedF32() - 2.0f) > 0.0001f || FMath::Abs(HDRPixel.GetGreenF32() - 0.5f) > 0.0001f || FMath::Abs(HDRPixel.GetBlueF32() - 0.25f) > 0.0001f || HDRPixel.GetAlphaF32() != 1.0f)
		return __LINE__;

	FPaletteSP Palette;
	Palette.Reset(new FPalette);
	Palette->m_aData[7] = FColor32(uint8(64), uint8(128), uint8(192), uint8(255));
	FBitmap Paletted;
	Paletted.Create(FBitmap::FMT_PALETTE8_SRGB, 1, 1);
	Paletted.SetPalette(Palette);
	Paletted.SetPixel8(0, 0, 7);
	FBitmap PaletteConverted;
	if (!Paletted.Convert(FBitmap::FMT_RGBA8_SRGB, PaletteConverted) || PaletteConverted.GetPixel(0, 0) != Palette->m_aData[7])
		return __LINE__;

	FBitmap Unchanged;
	Unchanged.Create(FBitmap::FMT_R8_LINEAR, 2, 1);
	Unchanged.SetPixel8(0, 0, 99);
	if (FloatSource.Convert(FBitmap::FMT_PALETTE8_SRGB, Unchanged) || Unchanged.GetFormat() != FBitmap::FMT_R8_LINEAR || Unchanged.GetPixel8(0, 0) != 99)
		return __LINE__;

	FBitmap InPlace;
	InPlace.Create(FBitmap::FMT_RGB8_LINEAR, 1, 1);
	InPlace.SetPixel(0, 0, FColor32Linear(uint8(16), uint8(32), uint8(64), uint8(255)));
	if (!InPlace.Convert(FBitmap::FMT_RGBA8_LINEAR, InPlace) || InPlace.GetFormat() != FBitmap::FMT_RGBA8_LINEAR || InPlace.GetPixel<FColor32Linear>(0, 0) != FColor32Linear(uint8(16), uint8(32), uint8(64), uint8(255)))
		return __LINE__;

	return 0;
}

// ----------------------------------------------------------------
// Function:	TestFBitmapTools_BitmapMoveSemantics
// Description:	FBitmap move operations must transfer ownership and copies must stay deep
// ----------------------------------------------------------------
static int TestFBitmapTools_BitmapMoveSemantics()
{
	FBitmap Source;
	Source.Create(FBitmap::FMT_RGBA8_LINEAR, 2, 1);
	Source.SetPixel(0, 0, FColor32Linear(uint8(10), uint8(20), uint8(30), uint8(255)));
	Source.SetPixel(1, 0, FColor32Linear(uint8(40), uint8(50), uint8(60), uint8(255)));

	void* pSourceData = Source.GetDataPtr();
	FBitmap Moved(FMove(Source));

	if (Source.IsValid())
		return __LINE__;
	if (Source.GetDataPtr() != nullptr || Source.GetWidth() != 0 || Source.GetHeight() != 0 || Source.GetFormat() != FBitmap::FMT_UNASSIGNED)
		return __LINE__;
	if (Moved.GetDataPtr() != pSourceData || Moved.GetWidth() != 2 || Moved.GetHeight() != 1 || Moved.GetFormat() != FBitmap::FMT_RGBA8_LINEAR)
		return __LINE__;
	if (Moved.GetPixel<FColor32Linear>(0, 0) != FColor32Linear(uint8(10), uint8(20), uint8(30), uint8(255)))
		return __LINE__;

	FBitmap AssignSource;
	AssignSource.Create(FBitmap::FMT_RGB8_LINEAR, 1, 1);
	AssignSource.SetPixel(0, 0, FColor32Linear(uint8(70), uint8(80), uint8(90), uint8(255)));

	void* pAssignData = AssignSource.GetDataPtr();
	FBitmap Assigned;
	Assigned.Create(FBitmap::FMT_RGBA8_LINEAR, 1, 1);
	Assigned = FMove(AssignSource);

	if (AssignSource.IsValid())
		return __LINE__;
	if (AssignSource.GetDataPtr() != nullptr || AssignSource.GetWidth() != 0 || AssignSource.GetHeight() != 0 || AssignSource.GetFormat() != FBitmap::FMT_UNASSIGNED)
		return __LINE__;
	if (Assigned.GetDataPtr() != pAssignData || Assigned.GetFormat() != FBitmap::FMT_RGB8_LINEAR)
		return __LINE__;
	if (Assigned.GetPixel<FColor32Linear>(0, 0) != FColor32Linear(uint8(70), uint8(80), uint8(90), uint8(255)))
		return __LINE__;

	FBitmap CopySource;
	CopySource.Create(FBitmap::FMT_RGBA8_LINEAR, 1, 1);
	CopySource.SetPixel(0, 0, FColor32Linear(uint8(100), uint8(110), uint8(120), uint8(255)));

	FBitmap CopyConstructed(CopySource);
	FBitmap CopyAssigned;
	CopyAssigned = CopySource;

	if (!CopySource.IsValid() || !CopyConstructed.IsValid() || !CopyAssigned.IsValid())
		return __LINE__;
	if (CopyConstructed.GetDataPtr() == CopySource.GetDataPtr() || CopyAssigned.GetDataPtr() == CopySource.GetDataPtr())
		return __LINE__;

	CopySource.SetPixel(0, 0, FColor32Linear(uint8(1), uint8(2), uint8(3), uint8(255)));

	if (CopyConstructed.GetPixel<FColor32Linear>(0, 0) != FColor32Linear(uint8(100), uint8(110), uint8(120), uint8(255)))
		return __LINE__;
	if (CopyAssigned.GetPixel<FColor32Linear>(0, 0) != FColor32Linear(uint8(100), uint8(110), uint8(120), uint8(255)))
		return __LINE__;

	return 0;
}

// ----------------------------------------------------------------
// Function:	TestFBitmapTools_GenerateMipmap_Uniform
// Description:	Averaging a uniform-color bitmap must reproduce the same color, for every LMipFilter
// ----------------------------------------------------------------
static int TestFBitmapTools_GenerateMipmap_Uniform()
{
	const FColor32Linear Color(uint8(100), uint8(150), uint8(200), uint8(255));
	const FBitmapTools::LMipFilter aFilters[] = { FBitmapTools::LMipFilter::BOX, FBitmapTools::LMipFilter::TRIANGLE, FBitmapTools::LMipFilter::KAISER };

	for (FBitmapTools::LMipFilter Filter : aFilters)
	{
		FBitmap Src;
		Src.Create(FBitmap::FMT_RGBA8_LINEAR, 8, 8);
		Src.ClearToColor(Color);

		FArray<FBitmap> Mips;
		if (!FBitmapTools::GenerateMipmapChain(Src, Mips, Filter) || Mips.IsEmpty())
			return __LINE__;
		const FBitmap& Dest = Mips[0];

		if (Dest.GetWidth() != 4 || Dest.GetHeight() != 4)
			return __LINE__;

		const int Tolerance = 1;
		for (int y = 0; y < Dest.GetHeight(); y++)
		{
			for (int x = 0; x < Dest.GetWidth(); x++)
			{
				const FColor32Linear Sampled = Dest.GetPixel<FColor32Linear>(x, y);
				if (FMath::Abs(int(Sampled.GetRedI8()) - int(Color.GetRedI8())) > Tolerance)
					return __LINE__;
				if (FMath::Abs(int(Sampled.GetGreenI8()) - int(Color.GetGreenI8())) > Tolerance)
					return __LINE__;
				if (FMath::Abs(int(Sampled.GetBlueI8()) - int(Color.GetBlueI8())) > Tolerance)
					return __LINE__;
			}
		}
	}

	return 0;
}

// ----------------------------------------------------------------
// Function:	TestFBitmapTools_GenerateMipmap_ColorSpace
// Description:	Mipmap filtering must use the selected RGB color space and preserve linear alpha
// ----------------------------------------------------------------
static int TestFBitmapTools_GenerateMipmap_ColorSpace()
{
	FBitmap Reinterpreted;
	Reinterpreted.Create(FBitmap::FMT_RGBA8_SRGB, 1, 1);
	Reinterpreted.SetPixel(0, 0, FColor32(uint8(128), uint8(64), uint8(32), uint8(255)));
	if (!Reinterpreted.ReinterpretColorSpace(FColorSpace::LINEAR) || Reinterpreted.GetFormat() != FBitmap::FMT_RGBA8_LINEAR)
		return __LINE__;
	const FColor32Linear ReinterpretedPixel = Reinterpreted.GetPixel<FColor32Linear>(0, 0);
	if (ReinterpretedPixel.GetRedI8() != 128 || ReinterpretedPixel.GetGreenI8() != 64 || ReinterpretedPixel.GetBlueI8() != 32)
		return __LINE__;

	FBitmap Src;
	Src.Create(FBitmap::FMT_RGBA8_SRGB, 2, 1);
	Src.SetPixel(0, 0, FColor32(uint8(0), uint8(0), uint8(0), uint8(0)));
	Src.SetPixel(1, 0, FColor32(uint8(255), uint8(255), uint8(255), uint8(255)));

	FArray<FBitmap> SRGBMips;
	if (!FBitmapTools::GenerateMipmapChain(Src, SRGBMips, FBitmapTools::LMipFilter::BOX) || SRGBMips.IsEmpty())
		return __LINE__;
	const FBitmap& SRGB = SRGBMips[0];
	const FColor32 SRGBPixel = SRGB.GetPixel(0, 0);
	if (SRGBPixel.GetRedI8() != 188 || SRGBPixel.GetGreenI8() != 188 || SRGBPixel.GetBlueI8() != 188 || SRGBPixel.GetAlphaI8() != 128)
		return __LINE__;

	Src.Create(FBitmap::FMT_RGBA8_LINEAR, 2, 1);
	Src.SetPixel(0, 0, FColor32Linear(uint8(0), uint8(0), uint8(0), uint8(0)));
	Src.SetPixel(1, 0, FColor32Linear(uint8(255), uint8(255), uint8(255), uint8(255)));
	FArray<FBitmap> LinearMips;
	if (!FBitmapTools::GenerateMipmapChain(Src, LinearMips, FBitmapTools::LMipFilter::BOX) || LinearMips.IsEmpty())
		return __LINE__;
	const FBitmap& Linear = LinearMips[0];
	const FColor32Linear LinearPixel = Linear.GetPixel<FColor32Linear>(0, 0);
	if (LinearPixel.GetRedI8() != 128 || LinearPixel.GetGreenI8() != 128 || LinearPixel.GetBlueI8() != 128 || LinearPixel.GetAlphaI8() != 128)
		return __LINE__;

	return 0;
}

// ----------------------------------------------------------------
// Function:	TestFBitmapTools_GenerateMipmapChain_Intermediates
// Description:	The complete chain must use unquantized intermediates and stop after the 1x1 mip
// ----------------------------------------------------------------
static int TestFBitmapTools_GenerateMipmapChain_Intermediates()
{
	FBitmap Src;
	Src.Create(FBitmap::FMT_R8_LINEAR, 4, 1);
	Src.SetPixel(0, 0, FColor32Linear(uint8(0), uint8(0), uint8(0), uint8(255)));
	Src.SetPixel(1, 0, FColor32Linear(uint8(0), uint8(0), uint8(0), uint8(255)));
	Src.SetPixel(2, 0, FColor32Linear(uint8(0), uint8(0), uint8(0), uint8(255)));
	Src.SetPixel(3, 0, FColor32Linear(uint8(1), uint8(0), uint8(0), uint8(255)));

	FArray<FBitmap> Mips;
	if (!FBitmapTools::GenerateMipmapChain(Src, Mips, FBitmapTools::LMipFilter::BOX) || Mips.GetNum() != 2)
		return __LINE__;
	if (Mips[0].GetWidth() != 2 || Mips[0].GetHeight() != 1 || Mips[1].GetWidth() != 1 || Mips[1].GetHeight() != 1)
		return __LINE__;

	// Encoding mip 1 rounds its second texel up to one. Filtering that encoded mip would
	// therefore round the final texel up too, while the unquantized 0.25 / 255 result is zero.
	if (Mips[0].GetPixel<FColor32Linear>(1, 0).GetRedI8() != 1)
		return __LINE__;
	if (Mips[1].GetPixel<FColor32Linear>(0, 0).GetRedI8() != 0)
		return __LINE__;

	FBitmap SinglePixel;
	SinglePixel.Create(FBitmap::FMT_RGBA8_SRGB, 1, 1);
	if (!FBitmapTools::GenerateMipmapChain(SinglePixel, Mips, FBitmapTools::LMipFilter::BOX) || !Mips.IsEmpty())
		return __LINE__;

	return 0;
}

// ----------------------------------------------------------------
// Function:	TestFBitmapTools_GenerateMipmap_FloatFormats
// Description:	Float formats must mip consistently for every LMipFilter
// ----------------------------------------------------------------
static int TestFBitmapTools_GenerateMipmap_FloatFormats()
{
	const FBitmapTools::LMipFilter aFilters[] = { FBitmapTools::LMipFilter::BOX, FBitmapTools::LMipFilter::TRIANGLE, FBitmapTools::LMipFilter::KAISER };
	const FBitmap::LFormat aFormats[] = { FBitmap::FMT_R32F_LINEAR, FBitmap::FMT_RGB32F_LINEAR, FBitmap::FMT_RGBA32F_LINEAR };

	for (FBitmap::LFormat Format : aFormats)
	{
		for (FBitmapTools::LMipFilter Filter : aFilters)
		{
			FBitmap Src;
			Src.Create(Format, 4, 4);

			for (int y = 0; y < 4; y++)
				for (int x = 0; x < 4; x++)
					Src.SetPixel(x, y, FColor128Linear(2.5f, 1.5f, 0.75f, 0.25f));

			FArray<FBitmap> Mips;
			if (!FBitmapTools::GenerateMipmapChain(Src, Mips, Filter) || Mips.IsEmpty())
				return __LINE__;
			const FBitmap& Dest = Mips[0];

			if (Dest.GetFormat() != Format)
				return __LINE__;
			if (Dest.GetWidth() != 2 || Dest.GetHeight() != 2)
				return __LINE__;

			const float32 Epsilon = 0.0001f;
			for (int y = 0; y < 2; y++)
			{
				for (int x = 0; x < 2; x++)
				{
					const FColor128Linear Sampled = Dest.GetPixel<FColor128Linear>(x, y);
					if (FMath::Abs(Sampled.GetRedF32() - 2.5f) > Epsilon)
						return __LINE__;

					if (Format != FBitmap::FMT_R32F_LINEAR)
					{
						if (FMath::Abs(Sampled.GetGreenF32() - 1.5f) > Epsilon)
							return __LINE__;
						if (FMath::Abs(Sampled.GetBlueF32() - 0.75f) > Epsilon)
							return __LINE__;
					}

					if (Format == FBitmap::FMT_RGBA32F_LINEAR && FMath::Abs(Sampled.GetAlphaF32() - 0.25f) > Epsilon)
						return __LINE__;
				}
			}
		}
	}

	return 0;
}

// ----------------------------------------------------------------
// Function:	TestFBitmapTools_GenerateMipmap_TriangleKaiserSmoke
// Description:	Triangle and Kaiser must produce a valid, correctly-sized result on non-uniform input
// ----------------------------------------------------------------
static int TestFBitmapTools_GenerateMipmap_TriangleKaiserSmoke()
{
	FBitmap Src;
	Src.Create(FBitmap::FMT_RGBA8_LINEAR, 16, 16);
	for (int y = 0; y < 16; y++)
		for (int x = 0; x < 16; x++)
			Src.SetPixel(x, y, FColor32Linear(uint8(x * 16), uint8(y * 16), uint8(128), uint8(255)));

	const FBitmapTools::LMipFilter aFilters[] = { FBitmapTools::LMipFilter::TRIANGLE, FBitmapTools::LMipFilter::KAISER };

	for (FBitmapTools::LMipFilter Filter : aFilters)
	{
		FArray<FBitmap> Mips;
		if (!FBitmapTools::GenerateMipmapChain(Src, Mips, Filter) || Mips.GetNum() < 2)
			return __LINE__;
		const FBitmap& Dest = Mips[1];

		if (Dest.GetWidth() != 4 || Dest.GetHeight() != 4)
			return __LINE__;

		for (int y = 0; y < 4; y++)
		{
			for (int x = 0; x < 4; x++)
			{
				// Tolerance accounts for weight-normalization rounding because Triangle and Kaiser taps are non-uniform
				const FColor32Linear Sampled = Dest.GetPixel<FColor32Linear>(x, y);
				if (Sampled.GetAlphaI8() < 253)
					return __LINE__;
			}
		}
	}

	return 0;
}

// ----------------------------------------------------------------
// Function:	TestFBitmapTools_ApplyFilter_R32F
// Description:	R32F filtering must preserve a uniform image
// ----------------------------------------------------------------
static int TestFBitmapTools_ApplyFilter_R32F()
{
	FBitmap Src;
	Src.Create(FBitmap::FMT_R32F_LINEAR, 3, 3);
	for (int y = 0; y < 3; y++)
		for (int x = 0; x < 3; x++)
			Src.SetPixel(x, y, FColor128Linear(4.0f, 0.0f, 0.0f, 1.0f));

	FBitmapTools::LFilter Filter;
	for (int y = 0; y < 3; y++)
		for (int x = 0; x < 3; x++)
			Filter[y][x] = 1.0f;
	Filter.SetScale(9.0f);

	FBitmap Dest;
	FBitmapTools::ApplyFilter(Src, Filter, Dest);

	if (Dest.GetFormat() != FBitmap::FMT_R32F_LINEAR)
		return __LINE__;

	for (int y = 0; y < 3; y++)
		for (int x = 0; x < 3; x++)
			if (FMath::Abs(Dest.GetPixel<FColor128Linear>(x, y).GetRedF32() - 4.0f) > 0.0001f)
				return __LINE__;

	return 0;
}

// ----------------------------------------------------------------
// Function:	TestFBitmapTools_SampleBilinear_Formats
// Description:	Direct-load formats must sample raw and exact-linear colors
// ----------------------------------------------------------------
static int TestFBitmapTools_SampleBilinear_Formats()
{
	FBitmap Grey;
	Grey.Create(FBitmap::FMT_R8_LINEAR, 1, 1);
	Grey.SetPixel8(0, 0, 128);

	const float32 GreyValue = float32(128) / 255.0f;
	if (!vec3::IsAlmostEqual(FBitmapTools::SampleBilinear(Grey, 0.5f, 0.5f, false), vec3(GreyValue), 0.0001f))
		return __LINE__;
	if (!vec3::IsAlmostEqual(FBitmapTools::SampleBilinearLinear(Grey, 0.5f, 0.5f, false), vec3(GreyValue), 0.0001f))
		return __LINE__;

	FBitmap RGB8;
	RGB8.Create(FBitmap::FMT_RGB8_LINEAR, 1, 1);
	RGB8.SetPixel(0, 0, FColor32Linear(uint8(32), uint8(64), uint8(128), uint8(255)));

	const vec3 RGB8Raw(float32(32) / 255.0f, float32(64) / 255.0f, float32(128) / 255.0f);
	if (!vec3::IsAlmostEqual(FBitmapTools::SampleBilinear(RGB8, 0.5f, 0.5f, false), RGB8Raw, 0.0001f))
		return __LINE__;
	if (!vec3::IsAlmostEqual(FBitmapTools::SampleBilinearLinear(RGB8, 0.5f, 0.5f, false), RGB8Raw, 0.0001f))
		return __LINE__;

	FBitmap RGBA8;
	RGBA8.Create(FBitmap::FMT_RGBA8_LINEAR, 1, 1);
	RGBA8.SetPixel(0, 0, FColor32Linear(uint8(16), uint8(96), uint8(192), uint8(255)));

	const vec3 RGBA8Raw(float32(16) / 255.0f, float32(96) / 255.0f, float32(192) / 255.0f);
	if (!vec3::IsAlmostEqual(FBitmapTools::SampleBilinear(RGBA8, 0.5f, 0.5f, false), RGBA8Raw, 0.0001f))
		return __LINE__;
	if (!vec3::IsAlmostEqual(FBitmapTools::SampleBilinearLinear(RGBA8, 0.5f, 0.5f, false), RGBA8Raw, 0.0001f))
		return __LINE__;

	FBitmap RGB8SRGB;
	RGB8SRGB.Create(FBitmap::FMT_RGB8_SRGB, 1, 1);
	RGB8SRGB.SetPixel(0, 0, FColor32(uint8(32), uint8(64), uint8(128), uint8(255)));

	if (!vec3::IsAlmostEqual(FBitmapTools::SampleBilinear(RGB8SRGB, 0.5f, 0.5f, false), RGB8Raw, 0.0001f))
		return __LINE__;
	const vec3 RGB8Linear = FColorTransfer::ToLinear(RGB8SRGB.GetPixel(0, 0)).ToVec3();
	if (!vec3::IsAlmostEqual(FBitmapTools::SampleBilinearLinear(RGB8SRGB, 0.5f, 0.5f, false), RGB8Linear, 0.0001f))
		return __LINE__;

	FBitmap RGBA8SRGB;
	RGBA8SRGB.Create(FBitmap::FMT_RGBA8_SRGB, 1, 1);
	RGBA8SRGB.SetPixel(0, 0, FColor32(uint8(16), uint8(96), uint8(192), uint8(255)));

	if (!vec3::IsAlmostEqual(FBitmapTools::SampleBilinear(RGBA8SRGB, 0.5f, 0.5f, false), RGBA8Raw, 0.0001f))
		return __LINE__;
	const vec3 RGBA8Linear = FColorTransfer::ToLinear(RGBA8SRGB.GetPixel(0, 0)).ToVec3();
	if (!vec3::IsAlmostEqual(FBitmapTools::SampleBilinearLinear(RGBA8SRGB, 0.5f, 0.5f, false), RGBA8Linear, 0.0001f))
		return __LINE__;

	FBitmap R32F;
	R32F.Create(FBitmap::FMT_R32F_LINEAR, 1, 1);
	R32F.SetPixel(0, 0, FColor128Linear(2.5f, 0.0f, 0.0f, 1.0f));

	if (!vec3::IsAlmostEqual(FBitmapTools::SampleBilinear(R32F, 0.5f, 0.5f, false), vec3(2.5f), 0.0001f))
		return __LINE__;
	if (!vec3::IsAlmostEqual(FBitmapTools::SampleBilinearLinear(R32F, 0.5f, 0.5f, false), vec3(2.5f), 0.0001f))
		return __LINE__;

	FBitmap RGB32F;
	RGB32F.Create(FBitmap::FMT_RGB32F_LINEAR, 1, 1);
	RGB32F.SetPixel(0, 0, FColor128Linear(1.0f, 2.0f, 4.0f, 1.0f));

	if (!vec3::IsAlmostEqual(FBitmapTools::SampleBilinear(RGB32F, 0.5f, 0.5f, false), vec3(1.0f, 2.0f, 4.0f), 0.0001f))
		return __LINE__;
	if (!vec3::IsAlmostEqual(FBitmapTools::SampleBilinearLinear(RGB32F, 0.5f, 0.5f, false), vec3(1.0f, 2.0f, 4.0f), 0.0001f))
		return __LINE__;

	FBitmap RGBA32F;
	RGBA32F.Create(FBitmap::FMT_RGBA32F_LINEAR, 1, 1);
	RGBA32F.SetPixel(0, 0, FColor128Linear(3.0f, 5.0f, 7.0f, 0.25f));

	if (!vec3::IsAlmostEqual(FBitmapTools::SampleBilinear(RGBA32F, 0.5f, 0.5f, false), vec3(3.0f, 5.0f, 7.0f), 0.0001f))
		return __LINE__;
	if (!vec3::IsAlmostEqual(FBitmapTools::SampleBilinearLinear(RGBA32F, 0.5f, 0.5f, false), vec3(3.0f, 5.0f, 7.0f), 0.0001f))
		return __LINE__;

	return 0;
}

// ----------------------------------------------------------------
// Function:	TestFBitmapTools_SampleBilinear_LinearApprox
// Description:	Approximate linear sampling must use square decoding before interpolation
// ----------------------------------------------------------------
static int TestFBitmapTools_SampleBilinear_LinearApprox()
{
	FBitmap Src;
	Src.Create(FBitmap::FMT_RGBA8_SRGB, 2, 2);
	Src.ClearToColor(FColor32(uint8(128), uint8(64), uint8(255), uint8(255)));

	const float32 Red = float32(128) / 255.0f;
	const float32 Green = float32(64) / 255.0f;
	const vec3 Raw = FBitmapTools::SampleBilinear(Src, 0.5f, 0.5f, false);
	const vec3 Linear = FBitmapTools::SampleBilinearLinearApprox(Src, 0.5f, 0.5f, false);

	if (!vec3::IsAlmostEqual(Raw, vec3(Red, Green, 1.0f), 0.0001f))
		return __LINE__;
	if (!vec3::IsAlmostEqual(Linear, vec3(Red * Red, Green * Green, 1.0f), 0.0001f))
		return __LINE__;

	return 0;
}

// ----------------------------------------------------------------
// Function:	TestFBitmapTools_SampleBilinear_Repeat
// Description:	Repeat addressing must wrap samples across the texture edge
// ----------------------------------------------------------------
static int TestFBitmapTools_SampleBilinear_Repeat()
{
	FBitmap Src;
	Src.Create(FBitmap::FMT_RGB8_LINEAR, 2, 1);
	Src.SetPixel(0, 0, FColor32Linear(uint8(0), uint8(0), uint8(0), uint8(255)));
	Src.SetPixel(1, 0, FColor32Linear(uint8(255), uint8(0), uint8(0), uint8(255)));

	const vec3 Sample = FBitmapTools::SampleBilinear(Src, 1.0f, 0.5f, true);
	if (!vec3::IsAlmostEqual(Sample, vec3(0.5f, 0.0f, 0.0f), 0.0001f))
		return __LINE__;

	return 0;
}

// ----------------------------------------------------------------
// Function:	TestFBitmapTools_AddAlphaOutline
// Description:	An outline must only fill transparent pixels around the original alpha mask
// ----------------------------------------------------------------
static int TestFBitmapTools_AddAlphaOutline()
{
	FBitmap Bitmap;
	Bitmap.Create(FBitmap::FMT_RGBA8_LINEAR, 5, 5);
	Bitmap.ClearToColor(FColor32Linear());

	const FColor32Linear SourceColor(10, 20, 30, 255);
	const FColor32Linear OutlineColor(1, 2, 3, 200);
	Bitmap.SetPixel(2, 2, SourceColor);
	FBitmapTools::AddAlphaOutline(Bitmap, OutlineColor, 1);

	if (Bitmap.GetPixel<FColor32Linear>(2, 2) != SourceColor)
		return __LINE__;

	for (int y = 1; y <= 3; y++)
	{
		for (int x = 1; x <= 3; x++)
		{
			if (x != 2 || y != 2)
			{
				if (Bitmap.GetPixel<FColor32Linear>(x, y) != OutlineColor)
					return __LINE__;
			}
		}
	}

	if (Bitmap.GetPixel<FColor32Linear>(0, 0) != FColor32Linear())
		return __LINE__;

	FBitmapTools::AddAlphaOutline(Bitmap, FColor32Linear(uint8(255), uint8(255), uint8(255), uint8(255)), 0);
	if (Bitmap.GetPixel<FColor32Linear>(0, 0) != FColor32Linear())
		return __LINE__;

	FBitmap SRGBBitmap;
	SRGBBitmap.Create(FBitmap::FMT_RGBA8_SRGB, 3, 3);
	SRGBBitmap.ClearToColor(FColor32());
	const FColor32 SRGBSourceColor(10, 20, 30, 255);
	const FColor32 SRGBOutlineColor(1, 2, 3, 200);
	SRGBBitmap.SetPixel(1, 1, SRGBSourceColor);
	FBitmapTools::AddAlphaOutline(SRGBBitmap, SRGBOutlineColor, 1);

	if (SRGBBitmap.GetPixel(1, 1) != SRGBSourceColor || SRGBBitmap.GetPixel(0, 0) != SRGBOutlineColor)
		return __LINE__;

	return 0;
}

F_UNITTEST_REGISTER("FBitmapTools", "ApplyFilter_Identity", TestFBitmapTools_ApplyFilter_Identity);
F_UNITTEST_REGISTER("FBitmapTools", "ApplyFilter_Shift", TestFBitmapTools_ApplyFilter_Shift);
F_UNITTEST_REGISTER("FBitmapTools", "ApplyFilter_UniformBoxBlur", TestFBitmapTools_ApplyFilter_UniformBoxBlur);
F_UNITTEST_REGISTER("FBitmapTools", "ApplyFilter_R32F", TestFBitmapTools_ApplyFilter_R32F);
F_UNITTEST_REGISTER("FBitmapTools", "BitmapFloatFormats", TestFBitmapTools_BitmapFloatFormats);
F_UNITTEST_REGISTER("FBitmap", "Convert", TestFBitmap_Convert);
F_UNITTEST_REGISTER("FBitmapTools", "BitmapMoveSemantics", TestFBitmapTools_BitmapMoveSemantics);
F_UNITTEST_REGISTER("FBitmapTools", "GenerateNormalMap_Flat", TestFBitmapTools_GenerateNormalMap_Flat);
F_UNITTEST_REGISTER("FBitmapTools", "GenerateNormalMap_Gradient", TestFBitmapTools_GenerateNormalMap_Gradient);
F_UNITTEST_REGISTER("FBitmapTools", "GenerateMipmap_Uniform", TestFBitmapTools_GenerateMipmap_Uniform);
F_UNITTEST_REGISTER("FBitmapTools", "GenerateMipmap_ColorSpace", TestFBitmapTools_GenerateMipmap_ColorSpace);
F_UNITTEST_REGISTER("FBitmapTools", "GenerateMipmapChain_Intermediates", TestFBitmapTools_GenerateMipmapChain_Intermediates);
F_UNITTEST_REGISTER("FBitmapTools", "GenerateMipmap_FloatFormats", TestFBitmapTools_GenerateMipmap_FloatFormats);
F_UNITTEST_REGISTER("FBitmapTools", "GenerateMipmap_TriangleKaiserSmoke", TestFBitmapTools_GenerateMipmap_TriangleKaiserSmoke);
F_UNITTEST_REGISTER("FBitmapTools", "SampleBilinear_Formats", TestFBitmapTools_SampleBilinear_Formats);
F_UNITTEST_REGISTER("FBitmapTools", "SampleBilinear_LinearApprox", TestFBitmapTools_SampleBilinear_LinearApprox);
F_UNITTEST_REGISTER("FBitmapTools", "SampleBilinear_Repeat", TestFBitmapTools_SampleBilinear_Repeat);
F_UNITTEST_REGISTER("FBitmapTools", "AddAlphaOutline", TestFBitmapTools_AddAlphaOutline);
