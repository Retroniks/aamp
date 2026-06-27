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

// TODO: Remove this
using FPaletteSP = FSharedPtr<FPalette>;

// ----------------------------------------------------------------
// Class:		FBitmap
// Description:	Graphical image representation
// ----------------------------------------------------------------
class FBitmap
{
public:
	// ----------------------------------------------------------------
	// Class:		LFilter
	// Description:	3x3 kernel filter
	// ----------------------------------------------------------------
	class LFilter
	{
	public:
		LFilter();
		~LFilter() { }

		fp32* operator [] (int32 y) { return m_pKernel[y]; }
		const fp32* operator [] (int32 y) const { return m_pKernel[y]; }

		void SetScale(fp32 Scale) { m_Scale = Scale; }
		void SetOffset(fp32 Offset) { m_Offset = Offset; }
		void SetRepeat(bool bRepeat) { m_bRepeat = bRepeat; }

	private:
		bool m_bRepeat;
		fp32 m_Scale;			// Sum / Scale
		fp32 m_Offset;
		fp32 m_pKernel[3][3];	// YxX
	};

	enum LFormat : uint8
	{
		FMT_UNASSIGNED,
		FMT_GREY8,				// 8-bit
		FMT_PALETTE8,			// 8-bit
		FMT_RGB8,				// 24-bit
		FMT_RGBA8,				// 32-bit
		FMT_RGB32F,				// 96-bit float - limited support
		MAX_FORMATS
	};

public:
	FBitmap();
	FBitmap(const FBitmap&);
	FBitmap(FBitmap&&);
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

	// Apply 3x3 kernel filter
	void ApplyFilter(const LFilter& Filter);
	// Apply 3x3 kernel filter and write result to another bitmap
	void ApplyFilter(const LFilter& Filter, FBitmap& rOutput);

	// Generate mipmap
	void GenerateMipmap(FBitmap& rDest, int MipLevel) const;
	// Generate normal map
	void GenerateNormalMap(FBitmap& rDest, fp32 Slope = 255.0f);

	// Returns duplicated bitmap data and caller is responsible for freeing using FMemory::Free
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
	void operator = (FBitmap&&);

private:
	void RepeatPosition(int& rX, int& rY);

	FPaletteSP m_Palette;
	void* m_pData;
	int32 m_Width;
	int32 m_Height;
	int32 m_Pitch;
	uint8 m_BytesPerPixel;
	LFormat m_Format;
};
