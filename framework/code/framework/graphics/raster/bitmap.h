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
		FMT_R8_LINEAR,			// 8-bit
		FMT_PALETTE8_SRGB,		// 8-bit
		FMT_RGB8_LINEAR,		// 24-bit
		FMT_RGBA8_LINEAR,		// 32-bit
		FMT_RGB8_SRGB,			// 24-bit
		FMT_RGBA8_SRGB,			// 32-bit
		FMT_R32F_LINEAR,		// 32-bit float
		FMT_RGB32F_LINEAR,		// 96-bit float
		FMT_RGBA32F_LINEAR,		// 128-bit float
		MAX_FORMATS
	};

public:
	FBitmap() = default;
	FBitmap(const FBitmap&);
	FBitmap(FBitmap&&) noexcept;
	~FBitmap();

	// Create bitmap
	bool Create(LFormat Format, int Width, int Height, void* pData = nullptr);
	// Read from input stream
	bool Read(FReader&);
	// Read from file
	bool Read(const FString& Filename);
	// Write to file
	bool Write(const FString& Filename) const;
	// Destroy bitmap
	void Destroy();

	// Clear all pixels to 0
	void ClearToBlack();
	// Clear an sRGB bitmap to the given sRGB color
	void ClearToColor(const FColor32& Color);
	// Clear a linear bitmap to the given linear 8-bit color
	void ClearToColor(const FColor32Linear& Color);
	// Clear a linear bitmap to the given linear float color
	void ClearToColor(const FColor128Linear& Color);
	// Blit sub-rectangle to another bitmap
	void Blit(FBitmap& rDstBitmap, ivec2 SrcPos, ivec2 DstPos, ivec2 Size);

	// Set pixel in an sRGB bitmap. Coordinate must be inside the bitmap boundaries
	void SetPixel(int x, int y, const FColor32& Color);
	// Set pixel in a linear bitmap. Coordinate must be inside the bitmap boundaries
	void SetPixel(int x, int y, const FColor32Linear& Color);
	// Set pixel in an sRGB bitmap. Will handle coordinates outside the bitmap boundaries
	void SetPixelSafe(int x, int y, const FColor32& Color);
	// Set pixel in a linear bitmap. Will handle coordinates outside the bitmap boundaries
	void SetPixelSafe(int x, int y, const FColor32Linear& Color);
	// Set raw 8-bit scalar or palette index. Coordinate must be inside the bitmap boundaries
	void SetPixel8(int x, int y, uint8 Color);
	// Set raw 8-bit scalar or palette index. Will handle coordinates outside the bitmap boundaries
	void SetPixel8Safe(int x, int y, uint8 Color);
	// Set pixel in a linear bitmap. Coordinate must be inside the bitmap boundaries
	void SetPixel(int x, int y, const FColor128Linear& Color);
	// Set pixel in a linear bitmap. Will handle coordinates outside the bitmap boundaries
	void SetPixelSafe(int x, int y, const FColor128Linear& Color);
	// Returns a raw 8-bit scalar or palette index at the given pixel coordinate
	uint8 GetPixel8(int x, int y) const;
	// Returns the stored sRGB color at the given pixel coordinate
	FColor32 GetPixel(int x, int y) const;
	// Returns a pixel from a linear bitmap in the requested linear representation
	template <typename T> T GetPixel(int x, int y) const;
	// Convert pixels to the selected format without modifying this bitmap
	bool Convert(LFormat Format, FBitmap& rDestBitmap) const;
	// Change the color-space interpretation without transforming stored pixels
	bool ReinterpretColorSpace(FColorSpace ColorSpace);
	// Returns duplicated bitmap data and caller is responsible for freeing it
	void* DuplicateData() const;

	// Returns true if the bitmap is valid/created
	bool IsValid() const;
	// Set palette to use with the format FMT_PALETTE8_SRGB
	void SetPalette(const FPaletteSP&);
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

	// Returns true if format stores sRGB color data
	static constexpr bool IsSRGBFormat(LFormat Format) { return Format == FMT_PALETTE8_SRGB || Format == FMT_RGB8_SRGB || Format == FMT_RGBA8_SRGB; }
	// Returns true if format stores linear data
	static constexpr bool IsLinearFormat(LFormat Format) { return Format == FMT_R8_LINEAR || Format == FMT_RGB8_LINEAR || Format == FMT_RGBA8_LINEAR || Format == FMT_R32F_LINEAR || Format == FMT_RGB32F_LINEAR || Format == FMT_RGBA32F_LINEAR; }
	// Returns true if format stores floating-point data
	static constexpr bool IsFloatFormat(LFormat Format) { return Format == FMT_R32F_LINEAR || Format == FMT_RGB32F_LINEAR || Format == FMT_RGBA32F_LINEAR; }

private:
	FColor32 GetPixelSRGB(int x, int y) const;
	FColor128Linear GetPixelLinear(int x, int y) const;

private:
	FPaletteSP m_Palette;
	void* m_pData = nullptr;
	int32 m_Width = 0;
	int32 m_Height = 0;
	int32 m_Pitch = 0;
	uint8 m_BytesPerPixel = 0;
	LFormat m_Format = FMT_UNASSIGNED;
};

// ----------------------------------------------------------------
// Function:	GetPixel
// Description:	N/A
// ----------------------------------------------------------------
template <typename T>
T FBitmap::GetPixel(int x, int y) const
{
	static_assert(std::is_same_v<T, FColor32Linear> || std::is_same_v<T, FColor128Linear>);
	F_ASSERT(IsLinearFormat(m_Format));

	if constexpr (std::is_same_v<T, FColor32Linear>)
		return FColorTransfer::ToLinear8(GetPixelLinear(x, y));
	else
		return GetPixelLinear(x, y);
}
