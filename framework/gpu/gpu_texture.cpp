// ----------------------------------------------------------------
// File: gpu_texture.cpp
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#include <framework/base/stream/file.h>
#include <framework/graphics/raster/bitmap.h>
#include "gpu_texture.h"
#include "gpu_context.h"

// ----------------------------------------------------------------
// Function:	TranslateBitmapFormat
// Description: N/A
// ----------------------------------------------------------------
static FGpuTextureFormat TranslateBitmapFormat(const FBitmap& Bitmap)
{
	switch (Bitmap.GetFormat())
	{
		case FBitmap::FMT_GREY8:
			return F_GPU_TEXTURE_FORMAT_R8;
		case FBitmap::FMT_RGB8:
			return F_GPU_TEXTURE_FORMAT_RGB8;
		case FBitmap::FMT_RGBA8:
			return F_GPU_TEXTURE_FORMAT_RGBA8;
		case FBitmap::FMT_RGB32F:
			return F_GPU_TEXTURE_FORMAT_RGB16F;
		default:
			F_ASSERT(false);
	}

	return F_GPU_TEXTURE_FORMAT_RGBA8;
}

// ----------------------------------------------------------------
// Function:	FGpuTexture
// Description: N/A
// ----------------------------------------------------------------
FGpuTexture::FGpuTexture()
{
	m_Flags = 0;
	m_Width = 0;
	m_Height = 0;
	m_pLocalData = nullptr;
	m_pResource = nullptr;
}

// ----------------------------------------------------------------
// Function:	~FGpuTexture
// Description: N/A
// ----------------------------------------------------------------
FGpuTexture::~FGpuTexture()
{
	Destroy();
}

// ----------------------------------------------------------------
// Function:	Create
// Description: N/A
// ----------------------------------------------------------------
bool FGpuTexture::Create(const FBitmap& Bitmap, FGpuTextureFilter Filter, FGpuTextureWrap Clamp)
{
	F_ASSERT(Bitmap.IsValid());
	Create(Bitmap.GetWidth(), Bitmap.GetHeight(), Bitmap.GetDataPtr(), TranslateBitmapFormat(Bitmap), Filter, Clamp);
	return true;
}

// ----------------------------------------------------------------
// Function:	Create
// Description: N/A
// ----------------------------------------------------------------
bool FGpuTexture::Create(const FString& Filename, FGpuTextureFilter Filter, FGpuTextureWrap Clamp)
{
	FBitmap Bitmap;
	FBlockFileReader Reader(Filename);

	if (Bitmap.Read(Reader))
		return Create(Bitmap, Filter, Clamp);

	return false;
}

// ----------------------------------------------------------------
// Function:	Create
// Description: N/A
// ----------------------------------------------------------------
void FGpuTexture::Create(int Width, int Height, const void* pData, FGpuTextureFormat Format, FGpuTextureFilter Filter, FGpuTextureWrap Clamp, int Flags)
{
	Destroy();

	void* pDataCopy = nullptr;

	if (pData)
	{
		const int nBytes = Width * Height * GetFormatBytesPerPixel(Format);
		pDataCopy = new uint8 [nBytes];
		FMemory::Copy(pDataCopy, pData, nBytes);
	}

	m_Width = Width;
	m_Height = Height;
	m_Format = Format;
	m_Filter = Filter;
	m_Clamp = Clamp;
	m_Flags = Flags;

	m_pLocalData = pDataCopy;
}

// ----------------------------------------------------------------
// Function:	Destroy
// Description: N/A
// ----------------------------------------------------------------
void FGpuTexture::Destroy()
{
	delete [] (uint8*)m_pLocalData.Exchange(nullptr);

	if (m_pResource)
	{
		m_pResource->OnDestroy();
		m_pResource = nullptr;
	}
}

// ----------------------------------------------------------------
// Function:	FetchTexel
// Description: N/A
// ----------------------------------------------------------------
vec3 FGpuTexture::FetchTexel(fp32 u, fp32 v) const
{
	F_ASSERT(m_pLocalData != nullptr);
	F_ASSERT(m_Format == F_GPU_TEXTURE_FORMAT_RGBA8);

	const uint x = FClamp(int(u * m_Width + 0.5f), 0, m_Width - 1);
	const uint y = FClamp(int(v * m_Height + 0.5f), 0, m_Height - 1);
	const uint8* pTexels = (uint8*)m_pLocalData.Load();
	pTexels += 4 * (y*m_Height + x);

	return vec3(pTexels[0], pTexels[1], pTexels[2]) * (1.0f / 255.0f);
}

// ----------------------------------------------------------------
// Function:	GetFormatBytesPerPixel
// Description: N/A
// ----------------------------------------------------------------
int FGpuTexture::GetFormatBytesPerPixel(FGpuTextureFormat Fmt)
{
	switch (Fmt)
	{
		case F_GPU_TEXTURE_FORMAT_R8:				return 1;
		case F_GPU_TEXTURE_FORMAT_RGB8:				return 3;
		case F_GPU_TEXTURE_FORMAT_RGBA8:			return 4;
		case F_GPU_TEXTURE_FORMAT_RGB10_A2:			return 4;
		case F_GPU_TEXTURE_FORMAT_SRGB8:			return 3;
		case F_GPU_TEXTURE_FORMAT_SRGB8_A8:			return 4;
		case F_GPU_TEXTURE_FORMAT_R16F:				return 4;
		case F_GPU_TEXTURE_FORMAT_R32F:				return 4;
		case F_GPU_TEXTURE_FORMAT_RGB16F:			return 3*4;
		case F_GPU_TEXTURE_FORMAT_RGBA16F:			return 4*4;
		case F_GPU_TEXTURE_FORMAT_R11F_G11F_B10F:	return 3*4;
		case F_GPU_TEXTURE_FORMAT_Z16:				return 2;
		case F_GPU_TEXTURE_FORMAT_Z24:				return 3;
		case F_GPU_TEXTURE_FORMAT_Z32:				return 4;
		case F_GPU_TEXTURE_FORMAT_Z24_S8:			return 4;
	}

	F_BREAKPOINT;
	return 0;
}
