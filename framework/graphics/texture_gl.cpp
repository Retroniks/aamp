// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// File: texture_gl.cpp
//
// Copyright (C) Markus Buretorp
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

#include <sdk/glew/glew.h>

#include <framework/base/file.h>
#include <framework/base/system.h>
#include <framework/base/string.h>
#include <framework/base/resourcefactory.h>
#include "renderdevice.h"
#include "texture.h"
#include "image.h"

using namespace NFramework;
using namespace NGraphicsKit;

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	CTexture
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
CTexture::CTexture()
{
	m_Width = m_Height = 0;
	m_hTexture = 0;

	SetTarget(RD_TEXTURE_2D);
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	~CTexture
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
CTexture::~CTexture()
{
	Destroy();
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	SetTarget
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void CTexture::SetTarget(ERenderDeviceTexture Target)
{
	m_Target = CRenderDevice::ConvertTexture(Target);
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	ChooseInternalFormat
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
ERenderDeviceFmtColor CTexture::ChooseInternalFormat(const CImage &Image)
{
	switch (Image.GetBitsPerPixel())
	{
		case 8: return RD_FMT_LUMINANCE8;
		case 24: return RD_FMT_RGB8;
		case 32: return RD_FMT_RGBA8;
	}

	F_BREAKPOINT();
	return EFmtColor(0);
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	ChooseFormat
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
uint CTexture::ChooseFormat(int InternalFormat)
{
	switch (InternalFormat)
	{
		case RD_FMT_LUMINANCE8:
		case RD_FMT_LUMINANCE16F:
		case RD_FMT_LUMINANCE32F:
			return GL_LUMINANCE;

		case RD_FMT_RGB8:
			return GL_RGB;

		case RD_FMT_RGBA8:
		case RD_FMT_RGBA16F:
		case RD_FMT_RGBA32F:
			return GL_RGBA;
	}

	F_BREAKPOINT();
	return 0;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	ChooseType
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
uint CTexture::ChooseType(int InternalFormat)
{
	switch (InternalFormat)
	{
		case RD_FMT_LUMINANCE16F:
		case RD_FMT_LUMINANCE32F:
			return GL_FLOAT;

		default:
			return GL_UNSIGNED_BYTE;
	}

	F_BREAKPOINT();
	return 0;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	Create
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void CTexture::Create()
{
	Destroy();
	glGenTextures(1, &m_hTexture);
	Bind(0);

	SetClamp(RD_TEXCLAMP_NOCLAMP);
	SetFilter(RD_TEXFILTER_NEAREST);

	RD_CHECKERRORS();
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	Create
// Description: Creates an empty 2D texture
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
bool CTexture::Create(int Width, int Height, EFmtColor Format)
{
	Create();

	m_Width = Width;
	m_Height = Height;

	if (!SendImage2D(m_Target, 0, m_Width, m_Height, Format, false))
	{
		Destroy();
		return false;
	}

	return true;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	Create
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
bool CTexture::Create(CInputStream &rStream, bool GenMipmaps)
{
	CImage Image;

	if (rStream.IsReady() && Image.Load(rStream))
	{
		Create();

		m_Width = Image.GetWidth();
		m_Height = Image.GetHeight();

		if (!SendImage2D(m_Target, Image, GenMipmaps))
		{
			Destroy();
			return false;
		}

		if (GenMipmaps)
			SetFilter(RD_TEXFILTER_TRILINEAR);
		else
			SetFilter(RD_TEXFILTER_BILINEAR);
	}
	else
		return false;

	return true;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	Create
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
bool CTexture::Create(const CImage &Image, bool GenMipmaps)
{
	if (!Image.IsOk())
		return false;

	Create();

	m_Width = Image.GetWidth();
	m_Height = Image.GetHeight();

	if (!SendImage2D(m_Target, Image.GetPtr(), m_Width, m_Height, ChooseInternalFormat(Image), GenMipmaps))
	{
		Destroy();
		return false;
	}

	if (GenMipmaps)
		SetFilter(RD_TEXFILTER_TRILINEAR);
	else
		SetFilter(RD_TEXFILTER_BILINEAR);

	return true;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	Create
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
bool CTexture::Create(const CString &Filename, bool GenMipmaps)
{
	CFileReader File(Filename.GetPtr());

	return Create(File, GenMipmaps);
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	Release
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void CTexture::Destroy()
{
	if (m_hTexture)
		glDeleteTextures(1, &m_hTexture);

	m_Width = m_Height = 0;
	m_hTexture = 0;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	Bind
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void CTexture::Bind(int iUnit) const
{
	glActiveTextureARB(GL_TEXTURE0 + iUnit);
	glBindTexture(m_Target, m_hTexture);
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	SetFilter
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void CTexture::SetFilter(ETexFilter Filter)
{
	Bind(0);

	switch (Filter)
	{
		case RD_TEXFILTER_NEAREST:
			glTexParameteri(m_Target, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
			glTexParameteri(m_Target, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
			break;
		case RD_TEXFILTER_BILINEAR:
			glTexParameteri(m_Target, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
			glTexParameteri(m_Target, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
			break;
		case RD_TEXFILTER_TRILINEAR:
			glTexParameteri(m_Target, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
			glTexParameteri(m_Target, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
			break;
		default:
			F_BREAKPOINT();
	}

	RD_CHECKERRORS();
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	SetClamp
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void CTexture::SetClamp(ETexClamp Clamp)
{
	Bind(0);

	switch (Clamp)
	{
		case RD_TEXCLAMP_NOCLAMP:
			glTexParameteri(m_Target, GL_TEXTURE_WRAP_R, GL_REPEAT);
			glTexParameteri(m_Target, GL_TEXTURE_WRAP_S, GL_REPEAT);
			glTexParameteri(m_Target, GL_TEXTURE_WRAP_T, GL_REPEAT);
			break;
		case RD_TEXCLAMP_CLAMPEDGE:
			glTexParameteri(m_Target, GL_TEXTURE_WRAP_R, GL_CLAMP_TO_EDGE);
			glTexParameteri(m_Target, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
			glTexParameteri(m_Target, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
			break;
		default:
			F_BREAKPOINT();
	}

	RD_CHECKERRORS();
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	SendImage2D
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
bool CTexture::SendImage2D(uint Target, const CImage &Image, bool GenMipmaps)
{
	return SendImage2D(Target, Image.GetPtr(), Image.GetWidth(), Image.GetHeight(), ChooseInternalFormat(Image), GenMipmaps);
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	SendImage2D
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
bool CTexture::SendImage2D(uint Target, const void *pData, int Width, int Height, EFmtColor InternalFormat, bool GenMipmaps)
{
	Bind(0);

	uint Format = ChooseFormat(InternalFormat);
	uint Type = ChooseType(InternalFormat);
	uint glInternalFormat = CRenderDevice::ConvertFmtColor(InternalFormat);

	if (GenMipmaps)
		gluBuild2DMipmaps(m_Target, glInternalFormat, Width, Height, Format, Type, pData);
	else
		glTexImage2D(m_Target, 0, glInternalFormat, Width, Height, 0, Format, Type, pData);

	RD_CHECKERRORS();

	return true;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	SendImage3D
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
bool CTexture::SendImage3D(uint Target, const void *pData, int Width, int Height, int Depth, EFmtColor InternalFormat)
{
	Bind(0);

	uint Format = ChooseFormat(InternalFormat);
	uint Type = ChooseType(InternalFormat);

	glTexImage3DEXT(Target, 0, InternalFormat, Width, Height, Depth, 0, Format, Type, pData);

	RD_CHECKERRORS();

	return true;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	GetDummyResource
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
TSharedPtr<CTexture> CTexture::GetDummyResource()
{
	static TSharedPtr<CTexture> Texture;

	if (Texture.IsNullPtr())
	{
		int Pixel = 0xFFFF8080;
		int Data[4] = { Pixel, Pixel, Pixel, Pixel };

		Texture = TSharedPtr<CTexture>(new CTexture);
		Texture->Create();
		Texture->SendImage2D(RD_TEXTURE_2D, Data, 2, 2, RD_FMT_RGBA8);
	}

	return Texture;
}
