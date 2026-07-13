// ----------------------------------------------------------------
// File: bitmap.cpp
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#include <sdk/stb_image/stb_image.h>
#include <sdk/stb_image/stb_image_write.h>
#include <framework/base/hash/hash.h>
#include <framework/base/io/virtualfilesystem.h>
#include <framework/base/memory/memory.h>
#include <framework/base/container/string.h>
#include <framework/base/types/color.h>
#include "bitmap.h"

static int8 g_pFormatToBPP[FBitmap::MAX_FORMATS] = { 0, 1, 1, 3, 4, 4, 12, 16 };

static uint32 g_Hash_BMP = FHash32("bmp");
static uint32 g_Hash_TGA = FHash32("tga");
static uint32 g_Hash_PNG = FHash32("png");
static uint32 g_Hash_JPG = FHash32("jpg");
static uint32 g_Hash_JPEG = FHash32("jpeg");

// ----------------------------------------------------------------
// Function:	LoadFloatBits
// Description:	Loads native float bits without aliasing through fp32*
// ----------------------------------------------------------------
static F_INLINE uint32 LoadFloatBits(const uint8* pData)
{
#if defined F_CPU_ENDIAN_LITTLE
	return uint32(pData[0]) | (uint32(pData[1]) << 8) | (uint32(pData[2]) << 16) | (uint32(pData[3]) << 24);
#elif defined F_CPU_ENDIAN_BIG
	return (uint32(pData[0]) << 24) | (uint32(pData[1]) << 16) | (uint32(pData[2]) << 8) | uint32(pData[3]);
#else
#	error "CPU endian not defined"
#endif
}

// ----------------------------------------------------------------
// Function:	StoreFloatBits
// Description:	Stores native float bits without aliasing through fp32*
// ----------------------------------------------------------------
static F_INLINE void StoreFloatBits(uint8* pData, uint32 Bits)
{
#if defined F_CPU_ENDIAN_LITTLE
	pData[0] = uint8(Bits);
	pData[1] = uint8(Bits >> 8);
	pData[2] = uint8(Bits >> 16);
	pData[3] = uint8(Bits >> 24);
#elif defined F_CPU_ENDIAN_BIG
	pData[0] = uint8(Bits >> 24);
	pData[1] = uint8(Bits >> 16);
	pData[2] = uint8(Bits >> 8);
	pData[3] = uint8(Bits);
#else
#	error "CPU endian not defined"
#endif
}

// ----------------------------------------------------------------
// Function:	LoadFloat
// Description:	Loads an untyped float component
// ----------------------------------------------------------------
static F_INLINE fp32 LoadFloat(const uint8* pData)
{
	return std::bit_cast<fp32>(LoadFloatBits(pData));
}

// ----------------------------------------------------------------
// Function:	StoreFloat
// Description:	Stores an untyped float component
// ----------------------------------------------------------------
static F_INLINE void StoreFloat(uint8* pData, fp32 Value)
{
	StoreFloatBits(pData, std::bit_cast<uint32>(Value));
}

// ----------------------------------------------------------------
// Function:	FBitmap
// Description:	N/A
// ----------------------------------------------------------------
FBitmap::FBitmap(const FBitmap& Bitmap)
	: FBitmap()
{
	*this = Bitmap;
}

// ----------------------------------------------------------------
// Function:	FBitmap
// Description:	N/A
// ----------------------------------------------------------------
FBitmap::FBitmap(FBitmap&& Bitmap) noexcept
	: FBitmap()
{
	m_Palette = FMove(Bitmap.m_Palette);
	m_pData = Bitmap.m_pData;
	m_Width = Bitmap.m_Width;
	m_Height = Bitmap.m_Height;
	m_Pitch = Bitmap.m_Pitch;
	m_BytesPerPixel = Bitmap.m_BytesPerPixel;
	m_Format = Bitmap.m_Format;

	Bitmap.m_Palette.Reset();
	Bitmap.m_pData = nullptr;
	Bitmap.m_Width = 0;
	Bitmap.m_Height = 0;
	Bitmap.m_Pitch = 0;
	Bitmap.m_BytesPerPixel = 0;
	Bitmap.m_Format = FMT_UNASSIGNED;
}

// ----------------------------------------------------------------
// Function:	~FBitmap
// Description:	N/A
// ----------------------------------------------------------------
FBitmap::~FBitmap()
{
	Destroy();
}

// ----------------------------------------------------------------
// Function:	Create
// Description:	N/A
// ----------------------------------------------------------------
bool FBitmap::Create(LFormat Format, int Width, int Height, void* pData)
{
	Destroy();

	F_ASSERT(Format >= 0 && Format < MAX_FORMATS);

	m_Width = Width;
	m_Height = Height;
	m_Format = Format;
	m_BytesPerPixel = g_pFormatToBPP[Format];
	m_Pitch = m_Width * m_BytesPerPixel;

	const int nBytes = m_Width * m_Height * m_BytesPerPixel;
	m_pData = new uint8 [nBytes];

	if (pData)
		FMemory::Copy(m_pData, pData, nBytes);

	return true;
}

// ----------------------------------------------------------------
// Function:	Read
// Description:	N/A
// ----------------------------------------------------------------
bool FBitmap::Read(FReader& rStream)
{
	if (!rStream.IsReady())
		return false;

	const uint32 FormatHash = rStream.GetFormatHash();

	if (FormatHash == g_Hash_BMP || FormatHash == g_Hash_TGA || FormatHash == g_Hash_PNG || FormatHash == g_Hash_JPG || FormatHash == g_Hash_JPEG)
	{
		int Width, Height, BytesPerPixel;
		int Size = int(rStream.GetSize() - rStream.GetPosition());
		FFixedArray<uint8> Data(Size);

		rStream.Read(Data.GetPtr(), Size);

		// Always load to RGBA8
		uint8* pBitmapData = stbi_load_from_memory(Data.GetPtr(), Size, &Width, &Height, &BytesPerPixel, STBI_rgb_alpha);

		if (pBitmapData)
		{
			Create(FMT_RGBA8, Width, Height);

			FMemory::Copy(m_pData, pBitmapData, m_Width * m_Height * m_BytesPerPixel);

			stbi_image_free(pBitmapData);

			return true;
		}
	}

	return false;
}

// ----------------------------------------------------------------
// Function:	Read
// Description:	N/A
// ----------------------------------------------------------------
bool FBitmap::Read(const FString& Filename)
{
	auto Reader = FVirtualFileSystem::OpenRead(Filename);
	if (!Reader)
		return false;

	return Read(Reader);
}

// ----------------------------------------------------------------
// Function:	Write
// Description:	N/A
// ----------------------------------------------------------------
bool FBitmap::Write(const FString& Filename) const
{
	if (m_Format == FMT_PALETTE8)
	{
		FBitmap Final;
		Final.Create(FMT_RGBA8, m_Width, m_Height);

		for (int y = 0; y < m_Height; y++)
		{
			for (int x = 0; x < m_Width; x++)
				Final.SetPixel(x, y, GetPixel(x, y));
		}

		return Final.Write(Filename);
	}

	int StbiFmt;
	switch (m_Format)
	{
		case FMT_GREY8:	StbiFmt = STBI_grey; break;
		case FMT_RGB8:	StbiFmt = STBI_rgb; break;
		case FMT_RGBA8:	StbiFmt = STBI_rgb_alpha; break;
		default: return false;
	}

	if (Filename.EndsWith(".tga", false))
		return stbi_write_tga(Filename.GetPtr(), m_Width, m_Height, StbiFmt, m_pData) != 0;
	if (Filename.EndsWith(".bmp", false))
		return stbi_write_bmp(Filename.GetPtr(), m_Width, m_Height, StbiFmt, m_pData) != 0;
	if (Filename.EndsWith(".png", false))
		return stbi_write_png(Filename.GetPtr(), m_Width, m_Height, StbiFmt, m_pData, m_Pitch) != 0;

	return false;
}

// ----------------------------------------------------------------
// Function:	Destroy
// Description:	N/A
// ----------------------------------------------------------------
void FBitmap::Destroy()
{
	delete [] reinterpret_cast<uint8*>(m_pData);
	m_Palette.Reset();
	m_pData = nullptr;
	m_Width = 0;
	m_Height = 0;
	m_Pitch = 0;
	m_BytesPerPixel = 0;
	m_Format = FMT_UNASSIGNED;
}

// ----------------------------------------------------------------
// Function:	ClearToBlack
// Description:	N/A
// ----------------------------------------------------------------
void FBitmap::ClearToBlack()
{
	FMemory::Zero(m_pData, m_Width*m_Height*m_BytesPerPixel);
}

// ----------------------------------------------------------------
// Function:	ClearToColor
// Description:	N/A
// ----------------------------------------------------------------
void FBitmap::ClearToColor(const FColor32& Color)
{
	for (int y = 0; y < m_Height; y++)
		for (int x = 0; x < m_Width; x++)
			SetPixel(x, y, Color);
}

// ----------------------------------------------------------------
// Function:	Blit
// Description:	N/A
// ----------------------------------------------------------------
void FBitmap::Blit(FBitmap& rDstBitmap, ivec2 SrcPos, ivec2 DstPos, ivec2 Size)
{
	F_ASSERT(m_Format == rDstBitmap.m_Format);
	F_ASSERT(Size.x > 0 && Size.y > 0);

	// Adjust source rectangle
	const ivec2 SrcAdjust(SrcPos.x < 0 ? -SrcPos.x : 0, SrcPos.y < 0 ? -SrcPos.y : 0);
	SrcPos += SrcAdjust;
	DstPos += SrcAdjust;
	Size -= SrcAdjust;

	// Adjust destination rectangle
	const ivec2 DstAdjust(DstPos.x < 0 ? -DstPos.x : 0, DstPos.y < 0 ? -DstPos.y : 0);
	SrcPos += DstAdjust;
	DstPos += DstAdjust;
	Size -= DstAdjust;

	// Clamp size
	Size.x = FMin3(Size.x, m_Width - SrcPos.x, rDstBitmap.m_Width - DstPos.x);
	Size.y = FMin3(Size.y, m_Height - SrcPos.y, rDstBitmap.m_Height - DstPos.y);

	const int ByteWidth = Size.x * m_BytesPerPixel;
	const int SrcPitch = GetPitch();
	const int DstPitch = rDstBitmap.GetPitch();
	uint8* pSrc = reinterpret_cast<uint8*>(m_pData) + SrcPos.y*SrcPitch + SrcPos.x*m_BytesPerPixel;
	uint8* pDst = reinterpret_cast<uint8*>(rDstBitmap.m_pData) + DstPos.y*DstPitch + DstPos.x*m_BytesPerPixel;

	for (int i = Size.y; i--;)
	{
		FMemory::Copy(pDst, pSrc, ByteWidth);
		pSrc += SrcPitch;
		pDst += DstPitch;
	}
}

// ----------------------------------------------------------------
// Function:	SetPixel
// Description:	N/A
// ----------------------------------------------------------------
void FBitmap::SetPixel(int x, int y, const FColor32& Color)
{
	F_ASSERT(m_pData != nullptr && x >= 0 && x < m_Width && y >= 0 && y < m_Height);

	uint8* pDest = reinterpret_cast<uint8*>(m_pData) + m_BytesPerPixel * (y * m_Width + x);

	if (m_Format == FMT_GREY8 || m_Format == FMT_PALETTE8)
	{
		*pDest = Color.GetRedI8();
	}
	else if (m_Format == FMT_RGB8)
	{
		*pDest++ = Color.GetRedI8();
		*pDest++ = Color.GetGreenI8();
		*pDest = Color.GetBlueI8();
	}
	else if (m_Format == FMT_RGBA8)
	{
		*pDest++ = Color.GetRedI8();
		*pDest++ = Color.GetGreenI8();
		*pDest++ = Color.GetBlueI8();
		*pDest = Color.GetAlphaI8();
	}
	else if (m_Format == FMT_R32F || m_Format == FMT_RGB32F || m_Format == FMT_RGBA32F)
	{
		SetPixelF(x, y, FColor128f(Color));
	}
	else
		F_BREAKPOINT; // Unsupported format
}

// ----------------------------------------------------------------
// Function:	SetPixelSafe
// Description:	N/A
// ----------------------------------------------------------------
void FBitmap::SetPixelSafe(int x, int y, const FColor32& Color)
{
	if (x >= 0 && x < m_Width && y >= 0 && y < m_Height)
		SetPixel(x, y, Color);
}

// ----------------------------------------------------------------
// Function:	SetPixel8
// Description:	N/A
// ----------------------------------------------------------------
void FBitmap::SetPixel8(int x, int y, uint8 Color)
{
	F_ASSERT(m_BytesPerPixel == 1);
	F_ASSERT(m_pData != nullptr && x >= 0 && x < m_Width && y >= 0 && y < m_Height);

	uint8* pDest = reinterpret_cast<uint8*>(m_pData) + y * m_Width + x;
	*pDest = Color;
}

// ----------------------------------------------------------------
// Function:	SetPixel8Safe
// Description:	N/A
// ----------------------------------------------------------------
void FBitmap::SetPixel8Safe(int x, int y, uint8 Color)
{
	if (x >= 0 && x < m_Width && y >= 0 && y < m_Height)
		SetPixel8(x, y, Color);
}

// ----------------------------------------------------------------
// Function:	SetPixelF
// Description:	N/A
// ----------------------------------------------------------------
void FBitmap::SetPixelF(int x, int y, const FColor128f& Color)
{
	F_ASSERT(m_pData != nullptr && x >= 0 && x < m_Width && y >= 0 && y < m_Height);

	uint8* pDest = reinterpret_cast<uint8*>(m_pData) + m_BytesPerPixel * (y * m_Width + x);

	if (m_Format == FMT_GREY8)
	{
		pDest[0] = F_COLOR_F2IC(Color.GetRedF32());
	}
	else if (m_Format == FMT_RGB8)
	{
		pDest[0] = F_COLOR_F2IC(Color.GetRedF32());
		pDest[1] = F_COLOR_F2IC(Color.GetGreenF32());
		pDest[2] = F_COLOR_F2IC(Color.GetBlueF32());
	}
	else if (m_Format == FMT_RGBA8)
	{
		pDest[0] = F_COLOR_F2IC(Color.GetRedF32());
		pDest[1] = F_COLOR_F2IC(Color.GetGreenF32());
		pDest[2] = F_COLOR_F2IC(Color.GetBlueF32());
		pDest[3] = F_COLOR_F2IC(Color.GetAlphaF32());
	}
	else if (m_Format == FMT_R32F)
	{
		StoreFloat(pDest, Color.GetRedF32());
	}
	else if (m_Format == FMT_RGB32F)
	{
		StoreFloat(pDest, Color.GetRedF32());
		StoreFloat(pDest + sizeof(fp32), Color.GetGreenF32());
		StoreFloat(pDest + 2 * sizeof(fp32), Color.GetBlueF32());
	}
	else if (m_Format == FMT_RGBA32F)
	{
		StoreFloat(pDest, Color.GetRedF32());
		StoreFloat(pDest + sizeof(fp32), Color.GetGreenF32());
		StoreFloat(pDest + 2 * sizeof(fp32), Color.GetBlueF32());
		StoreFloat(pDest + 3 * sizeof(fp32), Color.GetAlphaF32());
	}
	else
		F_BREAKPOINT; // Unsupported format
}

// ----------------------------------------------------------------
// Function:	SetPixelFSafe
// Description:	N/A
// ----------------------------------------------------------------
void FBitmap::SetPixelFSafe(int x, int y, const FColor128f& Color)
{
	if (x >= 0 && x < m_Width && y >= 0 && y < m_Height)
		SetPixelF(x, y, Color);
}

// ----------------------------------------------------------------
// Function:	GetPixel8
// Description:	N/A
// ----------------------------------------------------------------
uint8 FBitmap::GetPixel8(int x, int y) const
{
	F_ASSERT(m_pData != nullptr && x >= 0 && x < m_Width && y >= 0 && y < m_Height);
	F_ASSERT(m_BytesPerPixel == 1);

	const uint8* pSrc = reinterpret_cast<const uint8*>(m_pData) + y * m_Width + x;
	return *pSrc;
}

// ----------------------------------------------------------------
// Function:	GetPixel
// Description:	N/A
// ----------------------------------------------------------------
FColor32 FBitmap::GetPixel(int x, int y) const
{
	F_ASSERT(m_pData != nullptr && x >= 0 && x < m_Width && y >= 0 && y < m_Height);

	FColor32 Color;
	const uint8* pSrc = reinterpret_cast<const uint8*>(m_pData) + m_BytesPerPixel * (y * m_Width + x);

	if (m_Format == FMT_GREY8)
	{
		Color.SetRedI8(*pSrc);
		Color.SetGreenI8(*pSrc);
		Color.SetBlueI8(*pSrc);
		Color.SetAlphaI8(255);
	}
	else if (m_Format == FMT_PALETTE8)
	{
		Color = m_Palette->m_aData[*pSrc];
	}
	else if (m_Format == FMT_RGB8)
	{
		Color.SetRedI8(*pSrc++);
		Color.SetGreenI8(*pSrc++);
		Color.SetBlueI8(*pSrc);
		Color.SetAlphaI8(255);
	}
	else if (m_Format == FMT_RGBA8)
	{
		Color.SetRedI8(*pSrc++);
		Color.SetGreenI8(*pSrc++);
		Color.SetBlueI8(*pSrc++);
		Color.SetAlphaI8(*pSrc);
	}
	else if (m_Format == FMT_R32F || m_Format == FMT_RGB32F || m_Format == FMT_RGBA32F)
	{
		Color = FColor32(GetPixelF(x, y));
	}
	else
		F_BREAKPOINT; // Unsupported format

	return Color;
}

// ----------------------------------------------------------------
// Function:	GetPixelF
// Description:	N/A
// ----------------------------------------------------------------
FColor128f FBitmap::GetPixelF(int x, int y) const
{
	F_ASSERT(m_pData != nullptr && x >= 0 && x < m_Width && y >= 0 && y < m_Height);

	FColor128f Color;
	const uint8* pSrc = reinterpret_cast<const uint8*>(m_pData) + m_BytesPerPixel * (y * m_Width + x);

	if (m_Format == FMT_GREY8)
	{
		const fp32 Value = F_COLOR_I2F(pSrc[0]);
		Color = FColor128f(Value, Value, Value, 1.0f);
	}
	else if (m_Format == FMT_PALETTE8)
	{
		F_ASSERT(m_Palette);
		Color = FColor128f(m_Palette->m_aData[pSrc[0]]);
	}
	else if (m_Format == FMT_RGB8)
	{
		Color = FColor128f(pSrc[0], pSrc[1], pSrc[2], uint8(255));
	}
	else if (m_Format == FMT_RGBA8)
	{
		Color = FColor128f(pSrc[0], pSrc[1], pSrc[2], pSrc[3]);
	}
	else if (m_Format == FMT_R32F)
	{
		const fp32 Red = LoadFloat(pSrc);
		Color = FColor128f(Red, Red, Red, 1.0f);
	}
	else if (m_Format == FMT_RGB32F)
	{
		Color = FColor128f(LoadFloat(pSrc), LoadFloat(pSrc + sizeof(fp32)), LoadFloat(pSrc + 2 * sizeof(fp32)), 1.0f);
	}
	else if (m_Format == FMT_RGBA32F)
	{
		Color = FColor128f(LoadFloat(pSrc), LoadFloat(pSrc + sizeof(fp32)), LoadFloat(pSrc + 2 * sizeof(fp32)), LoadFloat(pSrc + 3 * sizeof(fp32)));
	}
	else
		F_BREAKPOINT; // Unsupported format

	return Color;
}

// ----------------------------------------------------------------
// Function:	IsValid
// Description:	N/A
// ----------------------------------------------------------------
bool FBitmap::IsValid() const
{
	return m_Width > 0 && m_Height > 0 && m_pData != nullptr;
}

// ----------------------------------------------------------------
// Function:	SetPalette
// Description:	N/A
// ----------------------------------------------------------------
void FBitmap::SetPalette(const FSharedPtr<FPalette>& Palette)
{
	m_Palette = Palette;
}

// ----------------------------------------------------------------
// Function:	operator =
// Description:	N/A
// ----------------------------------------------------------------
void FBitmap::operator = (const FBitmap& Bitmap)
{
	if (this != &Bitmap)
	{
		Destroy();

		if (Bitmap.GetDataPtr())
		{
			Create(Bitmap.GetFormat(), Bitmap.GetWidth(), Bitmap.GetHeight());
			SetPalette(Bitmap.GetPalette());

			FMemory::Copy(m_pData, Bitmap.GetDataPtr(), Bitmap.GetDataSize());
		}
	}
}

// ----------------------------------------------------------------
// Function:	operator =
// Description:	N/A
// ----------------------------------------------------------------
void FBitmap::operator = (FBitmap&& Bitmap) noexcept
{
	if (this != &Bitmap)
	{
		Destroy();

		m_Palette = FMove(Bitmap.m_Palette);
		m_pData = Bitmap.m_pData;
		m_Width = Bitmap.m_Width;
		m_Height = Bitmap.m_Height;
		m_Pitch = Bitmap.m_Pitch;
		m_BytesPerPixel = Bitmap.m_BytesPerPixel;
		m_Format = Bitmap.m_Format;

		Bitmap.m_Palette.Reset();
		Bitmap.m_pData = nullptr;
		Bitmap.m_Width = 0;
		Bitmap.m_Height = 0;
		Bitmap.m_Pitch = 0;
		Bitmap.m_BytesPerPixel = 0;
		Bitmap.m_Format = FMT_UNASSIGNED;
	}
}

// ----------------------------------------------------------------
// Function:	DuplicateData
// Description:	N/A
// ----------------------------------------------------------------
void* FBitmap::DuplicateData() const
{
	if (IsValid())
	{
		const int DataSize = GetDataSize();
		uint8* pData = new uint8 [DataSize];
		FMemory::Copy(pData, m_pData, DataSize);
		return pData;
	}

	return nullptr;
}
