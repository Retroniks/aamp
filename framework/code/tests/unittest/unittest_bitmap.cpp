// ----------------------------------------------------------------
// File: unittest_bitmap.cpp
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#include <framework/base/io/virtualfilesystem.h>
#include <framework/base/memory/memory.h>
#include <framework/graphics/raster/bitmap.h>
#include "unittest.h"

// ----------------------------------------------------------------
// Function:	FillBitmap
// Description:	Fills an RGBA bitmap with a pattern where every byte differs, alpha included
// ----------------------------------------------------------------
static void FillBitmap(FBitmap& rBitmap, int Width, int Height)
{
	rBitmap.Create(FBitmap::FMT_RGBA8_SRGB, Width, Height);

	uint8* pData = static_cast<uint8*>(rBitmap.GetDataPtr());
	for (int y = 0; y < Height; y++)
	{
		for (int x = 0; x < Width; x++)
		{
			uint8* pPixel = pData + y * rBitmap.GetPitch() + x * rBitmap.GetBytesPerPixel();
			pPixel[0] = uint8(x * 37 + y * 11 + 1);
			pPixel[1] = uint8(x * 13 + y * 53 + 2);
			pPixel[2] = uint8(x * 71 + y * 29 + 3);
			pPixel[3] = uint8(255 - (x * 17 + y * 7) % 100);
		}
	}
}

// ----------------------------------------------------------------
// Function:	RoundTrip
// Description:	Writes a bitmap to a virtual path, reads it back and compares it
// ----------------------------------------------------------------
static bool RoundTrip(const char* pPath)
{
	FBitmap Written;
	FillBitmap(Written, 5, 3);

	if (!Written.Write(pPath))
		return false;
	if (!FVirtualFileSystem::FileExists(pPath))
		return false;

	FBitmap Loaded;
	if (!Loaded.Read(pPath))
		return false;

	if (Loaded.GetWidth() != Written.GetWidth() || Loaded.GetHeight() != Written.GetHeight())
		return false;
	if (Loaded.GetBytesPerPixel() != Written.GetBytesPerPixel() || Loaded.GetPitch() != Written.GetPitch())
		return false;

	return FMemory::IsEqual(Loaded.GetDataPtr(), Written.GetDataPtr(), Written.GetDataSize());
}

// ----------------------------------------------------------------
// Function:	FUnitTest_FBitmap_Write
// Description:	N/A
// ----------------------------------------------------------------
static int FUnitTest_FBitmap_Write()
{
	FVirtualFileSystem::UnmountAll();
	if (!FVirtualFileSystem::MountRAM())
		return __LINE__;

	if (!RoundTrip("ram:/test.png"))
		return __LINE__;
	if (!RoundTrip("ram:/test.tga"))
		return __LINE__;
	if (!RoundTrip("ram:/test.bmp"))
		return __LINE__;

	// The extension is not case sensitive and a missing directory is created
	if (!RoundTrip("ram:/folder/nested/test.PNG"))
		return __LINE__;

	FBitmap Bitmap;
	FillBitmap(Bitmap, 2, 2);

	// An unknown extension fails without leaving a file behind
	if (Bitmap.Write("ram:/test.jpg") || FVirtualFileSystem::FileExists("ram:/test.jpg"))
		return __LINE__;

	// A drive that is not mounted fails
	if (Bitmap.Write("nodrive:/test.png"))
		return __LINE__;

	// A bitmap with no pixel format fails
	FBitmap Empty;
	if (Empty.Write("ram:/empty.png"))
		return __LINE__;

	FVirtualFileSystem::UnmountAll();

	return 0;
}
F_UNITTEST_REGISTER("FBitmap", "Write", FUnitTest_FBitmap_Write);
