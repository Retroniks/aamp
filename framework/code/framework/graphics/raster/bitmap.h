// ----------------------------------------------------------------
// File: bitmap.h
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#pragma once

#include <framework/base/base.h>
#include <framework/base/math/vec2.h>
#include <framework/base/types/color.h>
#include <framework/base/types/sharedptr.h>

class FString;
class FReader;
class FWriter;

// ----------------------------------------------------------------
// Class:		FPalette
// Description:	256 color palette
// ----------------------------------------------------------------
struct FPalette
{
	FColor32 m_aData[256];
};

// TODO Remove this
using FPaletteSP = FSharedPtr<FPalette>;

// ----------------------------------------------------------------
// Class:		FBitmap
// Description:	Graphical image representation
// ----------------------------------------------------------------
class FBitmap
{
public:
	enum LFormat : uint8
	{
		FMT_UNASSIGNED,
		FMT_GREY8,				// 8-bit
		FMT_PALETTE8,			// 8-bit
		FMT_RGB8,				// 24-bit
		FMT_RGBA8,				// 32-bit
		FMT_R32F,				// 32-bit float
		FMT_RGB32F,				// 96-bit float
		FMT_RGBA32F,			// 128-bit float
		MAX_FORMATS
	};

public:
	FBitmap() = default;
	FBitmap(const FBitmap&);
	FBitmap(FBitmap&&) noexcept;
	~FBitmap();

	// Create bitmap
	bool Create(LFormat Format, int Width, int Height, void* pData = nullptr);
	// Destroy bitmap
	void Destroy();

	// Read from input stream
	bool Read(FReader&);
	// Read from file
	bool Read(const FString& Filename);
	// Write to file
	bool Write(const FString& Filename) const;

	// Clear all pixels to 0
	void ClearToBlack();
	// Clear all pixels to the given color
	void ClearToColor(const FColor32& Color);
	// Blit sub-rectangle to another bitmap
	void Blit(FBitmap& rDstBitmap, ivec2 SrcPos, ivec2 DstPos, ivec2 Size);

	// Set palette to use with the format FMT_PALETTE8
	void SetPalette(const FPaletteSP&);
	// Set pixel color. Coordinate must be inside the bitmap boundaries
	void SetPixel(int x, int y, const FColor32& Color);
	// Set pixel color. Will handle coordinates outside the bitmap boundaries
	void SetPixelSafe(int x, int y, const FColor32& Color);
	// Set 8-bit pixel value. Coordinate must be inside the bitmap boundaries
	void SetPixel8(int x, int y, uint8 Color);
	// Set 8-bit pixel value. Will handle coordinates outside the bitmap boundaries
	void SetPixel8Safe(int x, int y, uint8 Color);
	// Set pixel color for float formats. Coordinate must be inside the bitmap boundaries
	void SetPixelF(int x, int y, const FColor128f& Color);
	// Set pixel color for float formats. Will handle coordinates outside the bitmap boundaries
	void SetPixelFSafe(int x, int y, const FColor128f& Color);
	// Returns the 8-bit value at the given pixel coordinate
	uint8 GetPixel8(int x, int y) const;
	// Returns the 32-bit color at the given pixel coordinate
	FColor32 GetPixel(int x, int y) const;
	// Returns the 127-bit float color at the given pixel coordinate
	FColor128f GetPixelF(int x, int y) const;

	// Returns duplicated bitmap data and caller is responsible for freeing it
	void* DuplicateData() const;

	// Returns true if the bitmap is valid/created
	bool IsValid() const;
	// Returns byte pitch of a horizontal row
	int GetPitch() const { return m_Pitch; }
	// Return width
	int GetWidth() const { return m_Width; }
	// Return height
	int GetHeight() const { return m_Height; }
	// Return bits per pixel of the selected format
	int GetBitsPerPixel() const { return m_BytesPerPixel << 3; }
	// Return bytes per pixel of the selected format
	int GetBytesPerPixel() const { return m_BytesPerPixel; }
	// Return width and height as a pair
	ivec2 GetDimensions() const { return ivec2(m_Width, m_Height); }
	// Returns the total data size
	int GetDataSize() const { return m_Height * m_Pitch; }
	// Returns the raw pointer to bitmap data
	void* GetDataPtr() { return m_pData; }
	// Returns the raw pointer to bitmap data
	const void* GetDataPtr() const { return m_pData; }
	// Return palette
	FPaletteSP GetPalette() const { return m_Palette; }
	// Return format
	LFormat GetFormat() const { return m_Format; }

	// Copy assign operator
	void operator = (const FBitmap&);
	// Move assign operator
	void operator = (FBitmap&&) noexcept;

private:
	FPaletteSP m_Palette;
	void* m_pData = nullptr;
	int32 m_Width = 0;
	int32 m_Height = 0;
	int32 m_Pitch = 0;
	uint8 m_BytesPerPixel = 0;
	LFormat m_Format = FMT_UNASSIGNED;
};
