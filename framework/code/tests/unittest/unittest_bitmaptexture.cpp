// ----------------------------------------------------------------
// File: unittest_bitmaptexture.cpp
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#include <framework/base/io/memorystream.h>
#include <framework/base/hash/hash.h>
#include <framework/graphics/raster/bitmaptexture.h>
#include "unittest.h"

// ----------------------------------------------------------------
// Function:	TestFBitmapTexture_BuildAndSample
// Description:	N/A
// ----------------------------------------------------------------
static int TestFBitmapTexture_BuildAndSample()
{
	FBitmap Bitmap;
	Bitmap.Create(FBitmap::FMT_RGBA8_LINEAR, 2, 2);
	Bitmap.SetPixel(0, 0, FColor32Linear(uint8(0), uint8(0), uint8(0), uint8(255)));
	Bitmap.SetPixel(1, 0, FColor32Linear(uint8(255), uint8(0), uint8(0), uint8(255)));
	Bitmap.SetPixel(0, 1, FColor32Linear(uint8(0), uint8(255), uint8(0), uint8(255)));
	Bitmap.SetPixel(1, 1, FColor32Linear(uint8(255), uint8(255), uint8(255), uint8(255)));

	FBitmapTexture Texture;
	Texture.Build(Bitmap);

	if (Texture.GetNumMips() != 2)
		return __LINE__;

	const vec3 Sample = Texture.SampleBilinear(0.5f, 0.5f, 0, false);
	if (!vec3::IsAlmostEqual(Sample, vec3(0.5f, 0.5f, 0.25f), 0.0001f))
		return __LINE__;

	return 0;
}

// ----------------------------------------------------------------
// Function:	TestFBitmapTexture_SampleBilinearLinear
// Description:	N/A
// ----------------------------------------------------------------
static int TestFBitmapTexture_SampleBilinearLinear()
{
	FBitmap Bitmap;
	Bitmap.Create(FBitmap::FMT_RGBA8_LINEAR, 1, 1);
	Bitmap.SetPixel(0, 0, FColor32Linear(uint8(128), uint8(64), uint8(255), uint8(255)));

	FBitmapTexture Texture;
	Texture.Build(Bitmap);

	const float32 Red = float32(128) / 255.0f;
	const float32 Green = float32(64) / 255.0f;
	const vec3 Linear = Texture.SampleBilinearLinear(0.5f, 0.5f, 0, false);

	if (!vec3::IsAlmostEqual(Linear, vec3(Red, Green, 1.0f), 0.0001f))
		return __LINE__;

	return 0;
}

// ----------------------------------------------------------------
// Function:	TestFBitmapTexture_MipSelection
// Description:	N/A
// ----------------------------------------------------------------
static int TestFBitmapTexture_MipSelection()
{
	FBitmap Bitmap;
	Bitmap.Create(FBitmap::FMT_RGBA8_LINEAR, 4, 2);
	Bitmap.ClearToColor(F_COLOR_WHITE_LINEAR);

	FBitmapTexture Texture;
	Texture.Build(Bitmap);

	if (Texture.GetNumMips() != 3)
		return __LINE__;
	if (Texture.GetAreaAverageMipLevel(8) != 0)
		return __LINE__;
	if (Texture.GetAreaAverageMipLevel(1) != 2)
		return __LINE__;
	if (Texture.GetMipLevelForFootprint(0.01f, 0.01f) != 0)
		return __LINE__;
	if (Texture.GetMipLevelForFootprint(0.5f, 0.5f) != 1)
		return __LINE__;
	if (Texture.GetMipLevelForFootprint(vec2(0.0f, 1.0f), vec2(0.25f, 0.0f)) != 1)
		return __LINE__;

	FBitmap LargeBitmap;
	LargeBitmap.Create(FBitmap::FMT_RGBA8_LINEAR, 32, 16);
	LargeBitmap.ClearToColor(F_COLOR_WHITE_LINEAR);

	FBitmapTexture LargeTexture;
	LargeTexture.Build(LargeBitmap);

	if (LargeTexture.GetAreaAverageMipLevel(10) != 2)
		return __LINE__;

	return 0;
}

// ----------------------------------------------------------------
// Function:	TestFBitmapTexture_StreamOperators
// Description:	N/A
// ----------------------------------------------------------------
static int TestFBitmapTexture_StreamOperators()
{
	FBitmap Bitmap;
	Bitmap.Create(FBitmap::FMT_RGBA8_LINEAR, 2, 1);
	Bitmap.SetPixel(0, 0, FColor32Linear(uint8(0), uint8(128), uint8(255), uint8(255)));
	Bitmap.SetPixel(1, 0, FColor32Linear(uint8(255), uint8(128), uint8(0), uint8(255)));

	FBitmapTexture Texture;
	Texture.Build(Bitmap);

	FMemoryWriter Writer;
	Writer << Texture;

	FMemoryReader Reader(Writer);
	FBitmapTexture Loaded;
	Reader >> Loaded;

	if (Loaded.GetNumMips() != 2)
		return __LINE__;

	const vec3 Sample = Loaded.SampleBilinear(0.5f, 0.5f, 0, false);
	if (!vec3::IsAlmostEqual(Sample, vec3(0.5f, float32(128) / 255.0f, 0.5f), 0.0001f))
		return __LINE__;

	FMemoryWriter ManualWriter;
	ManualWriter << FHash32("TRAYTEX2") << uint8(FBitmap::FMT_RGBA8_LINEAR) << uint16(2) << uint16(1) << uint16(2);
	ManualWriter.Write(Bitmap.GetDataPtr(), Bitmap.GetDataSize());

	FBitmap SerializedMip;
	SerializedMip.Create(FBitmap::FMT_RGBA8_LINEAR, 1, 1);
	SerializedMip.SetPixel(0, 0, FColor32Linear(uint8(255), uint8(0), uint8(0), uint8(255)));
	ManualWriter.Write(SerializedMip.GetDataPtr(), SerializedMip.GetDataSize());

	FMemoryReader ManualReader(ManualWriter);
	FBitmapTexture ManuallyLoaded;
	ManualReader >> ManuallyLoaded;

	if (ManuallyLoaded.GetNumMips() != 2)
		return __LINE__;

	const vec3 MipSample = ManuallyLoaded.SampleBilinear(0.5f, 0.5f, 1, false);
	if (!vec3::IsAlmostEqual(MipSample, vec3(1.0f, 0.0f, 0.0f), 0.0001f))
		return __LINE__;

	return 0;
}

F_UNITTEST_REGISTER("FBitmapTexture", "BuildAndSample", TestFBitmapTexture_BuildAndSample);
F_UNITTEST_REGISTER("FBitmapTexture", "SampleBilinearLinear", TestFBitmapTexture_SampleBilinearLinear);
F_UNITTEST_REGISTER("FBitmapTexture", "MipSelection", TestFBitmapTexture_MipSelection);
F_UNITTEST_REGISTER("FBitmapTexture", "StreamOperators", TestFBitmapTexture_StreamOperators);
