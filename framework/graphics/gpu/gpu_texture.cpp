// ----------------------------------------------------------------
// File: gpu_texture.cpp
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#include <framework/base/memory/memory.h>
#include <framework/graphics/raster/bitmap.h>
#include "gpu_texture.h"

// ----------------------------------------------------------------
// Function:	TranslateBitmapFormat
// Description:	N/A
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
// Function:	~FGpuTextureDesc
// Description:	N/A
// ----------------------------------------------------------------
FGpuTextureDesc::~FGpuTextureDesc()
{
	if (m_bFreeData)
	{
		for (int i = 0; i < F_GPU_MAX_MIP_LEVELS; i++)
			FMemory::Free(const_cast<void*>(m_aData[i]));
	}
}

// ----------------------------------------------------------------
// Function:	LoadBitmap
// Description:	N/A
// ----------------------------------------------------------------
bool FGpuTextureDesc::LoadBitmap(const FBitmap& Bitmap, bool bGenerateMips, bool bTemporaryBitmap)
{
	F_ASSERT(Bitmap.IsValid());
	F_ASSERT(m_Type == F_GPU_TEXTURE_2D);

	// Reject bitmaps that exceed maximum texture size
	if (Bitmap.GetWidth() > F_GPU_MAX_TEXTURE_SIZE || Bitmap.GetHeight() > F_GPU_MAX_TEXTURE_SIZE)
		return false;

	m_Format = TranslateBitmapFormat(Bitmap);
	m_Width = uint16(Bitmap.GetWidth());
	m_Height = uint16(Bitmap.GetHeight());
	m_Flags = bGenerateMips ? F_GPU_TEXTURE_FLAG_MIPMAPS : 0;

	// Use bitmap data directly if it's persistent and no mipmaps are requested, otherwise duplicate the data
	if (!bTemporaryBitmap && !bGenerateMips)
	{
		m_aData[0] = Bitmap.GetDataPtr();
		m_bFreeData = false;
	}
	else
	{
		m_aData[0] = Bitmap.DuplicateData();
		m_bFreeData = true;
	}

	// Generate mipmaps if requested
	if (bGenerateMips)
	{
		const int nMipLevels = FGpuTexture::GetNumMipLevels(m_Width, m_Height, 0);
		for (int i = 1; i < nMipLevels; i++)
		{
			FBitmap Mipmap;
			Bitmap.GenerateMipmap(Mipmap, i);
			m_aData[i] = Mipmap.DuplicateData();
		}
	}

	return true;
}

// ----------------------------------------------------------------
// Function:	LoadBitmapFile
// Description:	N/A
// ----------------------------------------------------------------
bool FGpuTextureDesc::LoadBitmapFile(const FString& Filepath, bool bGenerateMips)
{
	FBitmap Bitmap;
	if (!Bitmap.Read(Filepath))
		return false;

	return LoadBitmap(Bitmap, bGenerateMips, true);
}

// ----------------------------------------------------------------
// Function:	Validate
// Description:	N/A
// ----------------------------------------------------------------
bool FGpuTextureDesc::Validate() const
{
	if (m_Width <= 0 || m_Height <= 0)
		return false;

	// Type-specific validation
	if (m_Type == F_GPU_TEXTURE_3D)
	{
		if (m_Depth <= 0)
			return false;
	}
	else if (m_Type == F_GPU_TEXTURE_CUBE)
	{
		if (m_Width != m_Height)
			return false;
		if (m_Depth != 0)
			return false;
	}
	else if (m_Type == F_GPU_TEXTURE_2D_ARRAY)
	{
		if (m_Depth <= 0)
			return false;
	}
	else // F_GPU_TEXTURE_2D
	{
		if (m_Depth != 0)
			return false;
	}

	// Data is optional, if base level is absent all levels must be absent
	if (m_aData[0] == nullptr)
	{
		for (int i = 1; i < F_GPU_MAX_MIP_LEVELS; i++)
		{
			if (m_aData[i] != nullptr)
				return false;
		}
		return true;
	}

	// Base level is present
	const bool bMipmaps = (m_Flags & F_GPU_TEXTURE_FLAG_MIPMAPS) != 0;
	const int MipDepth = m_Type == F_GPU_TEXTURE_3D ? int(m_Depth) : 0;
	const int nMipLevels = FGpuTexture::GetNumMipLevels(m_Width, m_Height, MipDepth);
	const int nExpectedLevels = bMipmaps ? nMipLevels : 1;

	for (int i = 0; i < F_GPU_MAX_MIP_LEVELS; i++)
	{
		const bool bExpected = i < nExpectedLevels;
		const bool bPresent = m_aData[i] != nullptr;
		if (bExpected != bPresent)
			return false;
	}

	return true;
}

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

// ----------------------------------------------------------------
// Function:	FGpuTexture
// Description:	Initialize from a descriptor
// ----------------------------------------------------------------
FGpuTexture::FGpuTexture(const FGpuTextureDesc& Desc)
{
	m_Type = Desc.m_Type;
	m_Format = Desc.m_Format;
	m_Width = Desc.m_Width;
	m_Height = Desc.m_Height;
	m_Depth = Desc.m_Depth;
	m_Flags = Desc.m_Flags;
}

// ----------------------------------------------------------------
// Function:	GetNumMipLevels
// Description:	N/A
// ----------------------------------------------------------------
int FGpuTexture::GetNumMipLevels(int Width, int Height, int Depth)
{
	F_ASSERT(Width > 0 && Height > 0 && Depth >= 0);
	return 1 + FMath::Log2(uint32(FMax3(Width, Height, Depth)));
}

// ----------------------------------------------------------------
// Function:	GetFormatBytesPerPixel
// Description:	N/A
// ----------------------------------------------------------------
int FGpuTexture::GetFormatBytesPerPixel(FGpuTextureFormat Format)
{
	switch (Format)
	{
		case F_GPU_TEXTURE_FORMAT_R8:				return 1;
		case F_GPU_TEXTURE_FORMAT_RGB8:				return 3;
		case F_GPU_TEXTURE_FORMAT_RGBA8:			return 4;
		case F_GPU_TEXTURE_FORMAT_RGB10_A2:			return 4;
		case F_GPU_TEXTURE_FORMAT_SRGB8:			return 3;
		case F_GPU_TEXTURE_FORMAT_SRGB8_A8:			return 4;
		case F_GPU_TEXTURE_FORMAT_R16F:				return 2;
		case F_GPU_TEXTURE_FORMAT_R32F:				return 4;
		case F_GPU_TEXTURE_FORMAT_RGB16F:			return 3*2;
		case F_GPU_TEXTURE_FORMAT_RGBA16F:			return 4*2;
		case F_GPU_TEXTURE_FORMAT_R11F_G11F_B10F:	return 4;
		case F_GPU_TEXTURE_FORMAT_RG8:				return 2;
		case F_GPU_TEXTURE_FORMAT_RG16F:			return 2*2;
		case F_GPU_TEXTURE_FORMAT_RGBA32F:			return 4*4;
		case F_GPU_TEXTURE_FORMAT_R32UI:			return 4;
		case F_GPU_TEXTURE_FORMAT_Z16:				return 2;
		case F_GPU_TEXTURE_FORMAT_Z24:				return 3;
		case F_GPU_TEXTURE_FORMAT_Z32:				return 4;
		case F_GPU_TEXTURE_FORMAT_Z24_S8:			return 4;
	}

	F_BREAKPOINT;
	return 0;
}
