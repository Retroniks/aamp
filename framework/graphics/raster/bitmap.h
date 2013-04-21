// ----------------------------------------------------------------
// File: bitmap.h
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#pragma once

#include <framework/base/base.h>
#include <framework/base/math/vec2.h>
#include <framework/base/adt/smartptr.h>
#include <framework/graphics/util/color.h>

class FInputStream;
class FOutputStream;

// ----------------------------------------------------------------
// Class:		FPalette
// Description: 256 color palette
// ----------------------------------------------------------------
struct FPalette
{
	FColor32 m_Data[256];
};

typedef FSharedPtr<FPalette> FPaletteSP;

// ----------------------------------------------------------------
// Class:		FBitmap
// Description: Graphical image representation
// ----------------------------------------------------------------
class FBitmap
{
public:
	// ----------------------------------------------------------------
	// Class:		LFilter
	// Description: 3x3 kernel filter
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

	enum LFormat
	{
		FMT_UNASSIGNED,
		FMT_GREY8,			// 8-bit
		FMT_PALETTE8,		// 8-bit
		FMT_RGB8,			// 24-bit
		FMT_RGBA8,			// 32-bit
		MAX_FORMATS
	};

public:
	FBitmap();
	FBitmap(const FBitmap&);
	~FBitmap();

	bool Create(LFormat Format, int Width, int Height, void* pData = nullptr);
	void Destroy();

	bool Load(FInputStream&);
	bool Load(const FString& Filename);
	bool Save(const FString& Filename) const;

	void ClearToBlack();
	void ClearToColor(const FColor32& Color);

	void Blit(FBitmap& rDstBitmap, ivec2 SrcPos, ivec2 DstPos, ivec2 Size);

	void SetRawData(uint8* pData);
	void SetPalette(const FPaletteSP&);
	void SetPixel(int x, int y, const FColor32& Color);
	void SetPixelSafe(int x, int y, const FColor32& Color);
	void SetPixel8(int x, int y, uint8 Color);
	void SetPixel8Safe(int x, int y, uint8 Color);
	uint8 GetPixel8(int x, int y) const;
	FColor32 GetPixel(int x, int y) const;
	FColor32 GetPixelSafe(int x, int y) const;
	FColor32 MakeColor(int r, int g, int b, int a = 255);

	void ApplyFilter(const LFilter& Filter);
	void ApplyFilter(const LFilter& Filter, FBitmap& rOutput);

	void GenerateMipmap(FBitmap& rDest, int MipLevel);
	void GenerateNormalMap(FBitmap& rDest, fp32 Slope = 255.0f);

	bool IsValid() const;
	int GetPitch() const			{ return m_Width; }
	int GetWidth() const			{ return m_Width; }
	int GetHeight() const			{ return m_Height; }
	int GetBitsPerPixel() const		{ return m_BytesPerPixel << 3; }
	int GetBytesPerPixel() const	{ return m_BytesPerPixel; }
	int GetDataSize() const			{ return m_Width * m_Height * m_BytesPerPixel; }
	ivec2 GetDimensions() const		{ return ivec2(m_Width, m_Height); }
	uint8* GetDataPtr()				{ return m_pData; }
	const uint8* GetDataPtr() const	{ return m_pData; }
	FPaletteSP GetPalette() const	{ return m_Palette; }
	LFormat GetFormat() const		{ return m_Format; }

	void operator = (const FBitmap&);

private:
	void RepeatPosition(int& rX, int& rY);

	FPaletteSP m_Palette;
	uint8* m_pData;
	int16 m_Width;
	int16 m_Height;
	uint8 m_BytesPerPixel;
	LFormat m_Format : 8;
};
