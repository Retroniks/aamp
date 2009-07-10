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

	SetTarget(TARGET_TEXTURE_2D);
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
void CTexture::SetTarget(uint Target)
{
	m_Target = Target;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	ChooseInternalFormat
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
EColorFormat CTexture::ChooseInternalFormat(const CImage &Image)
{
	switch (Image.GetBitsPerPixel())
	{
		case 8: return FORMAT_LUMINANCE8;
		case 16: return FORMAT_RGB8;
		case 24: return FORMAT_RGB8;
		case 32: return FORMAT_RGBA8;
	}

	F_BREAKPOINT();
	return FORMAT_UNDEFINED;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	ChooseFormat
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
uint CTexture::ChooseFormat(int InternalFormat)
{
	switch (InternalFormat)
	{
		case FORMAT_LUMINANCE8:
		case FORMAT_LUMINANCE16F:
		case FORMAT_LUMINANCE32F:
			return GL_LUMINANCE;

		case FORMAT_RGB8:
		case FORMAT_RGB16F:
		case FORMAT_RGB32F:
			return GL_RGB;

		case FORMAT_RGBA8:
		case FORMAT_RGBA16F:
		case FORMAT_RGBA32F:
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
		case FORMAT_LUMINANCE16F:
		case FORMAT_LUMINANCE32F:
			return GL_FLOAT;

		default:
			return GL_UNSIGNED_BYTE;
	}

	F_BREAKPOINT();
	return 0;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	GetBytesPerPixelFromFormat
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
int CTexture::GetBytesPerPixelFromFormat(int Format)
{
	switch (Format)
	{
		case FORMAT_LUMINANCE8:
			return 1;

		case FORMAT_LUMINANCE16F:
		case FORMAT_LUMINANCE32F:
			return 4;

		case FORMAT_RGB8:
			return 3;

		case FORMAT_RGBA8:
			return 4;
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

	SetWrap(WRAP_REPEAT);
	SetFilter(FILTER_NEAREST, FILTER_NEAREST);

	CheckError();
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	Create
// Description: Creates an empty 2D texture
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
bool CTexture::Create(int Width, int Height, EColorFormat Format)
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
			SetFilter(FILTER_LINEAR_MIPMAP, FILTER_LINEAR);
		else
			SetFilter(FILTER_LINEAR, FILTER_LINEAR);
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
		SetFilter(FILTER_LINEAR_MIPMAP, FILTER_LINEAR);
	else
		SetFilter(FILTER_LINEAR, FILTER_LINEAR);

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
void CTexture::SetFilter(ETextureFilter Minification, ETextureFilter Magnification)
{
	Bind(0);

	switch (Minification)
	{
		case FILTER_NEAREST:
			glTexParameteri(m_Target, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
			break;

		case FILTER_NEAREST_MIPMAP:
			glTexParameteri(m_Target, GL_TEXTURE_MIN_FILTER, GL_NEAREST_MIPMAP_NEAREST);
			break;

		case FILTER_LINEAR:
			glTexParameteri(m_Target, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
			break;

		case FILTER_LINEAR_MIPMAP:
			glTexParameteri(m_Target, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
			break;

		default:
			F_BREAKPOINT();
	}

	switch (Magnification)
	{
		case FILTER_NEAREST:
			glTexParameteri(m_Target, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
			break;

		case FILTER_LINEAR:
			glTexParameteri(m_Target, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
			break;

		default:
			F_BREAKPOINT();
	}

	CheckError();
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	SetWrap
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void CTexture::SetWrap(int Wrap)
{
	if (m_Target == CTexture::TARGET_TEXTURE_RECT)
		return;

	Bind(0);

	switch (Wrap)
	{
		case WRAP_REPEAT:
			glTexParameteri(m_Target, GL_TEXTURE_WRAP_R, GL_REPEAT);
			glTexParameteri(m_Target, GL_TEXTURE_WRAP_S, GL_REPEAT);
			glTexParameteri(m_Target, GL_TEXTURE_WRAP_T, GL_REPEAT);
			break;

		case WRAP_CLAMP:
			glTexParameteri(m_Target, GL_TEXTURE_WRAP_R, GL_CLAMP);
			glTexParameteri(m_Target, GL_TEXTURE_WRAP_S, GL_CLAMP);
			glTexParameteri(m_Target, GL_TEXTURE_WRAP_T, GL_CLAMP);
			break;

		case WRAP_CLAMP_TO_EDGE:
			glTexParameteri(m_Target, GL_TEXTURE_WRAP_R, GL_CLAMP_TO_EDGE);
			glTexParameteri(m_Target, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
			glTexParameteri(m_Target, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
			break;

		default:
			F_BREAKPOINT();
	}

	CheckError();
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
bool CTexture::SendImage2D(uint Target, const void *pData, int Width, int Height, EColorFormat InternalFormat, bool GenMipmaps)
{
	Bind(0);

	uint Format = ChooseFormat(InternalFormat);
	uint Type = ChooseType(InternalFormat);

	if (GenMipmaps)
		gluBuild2DMipmaps(Target, InternalFormat, Width, Height, Format, Type, pData);
	else
		glTexImage2D(Target, 0, InternalFormat, Width, Height, 0, Format, Type, pData);

	CheckError();

	return true;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	SendImage3D
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
bool CTexture::SendImage3D(uint Target, const void *pData, int Width, int Height, int Depth, EColorFormat InternalFormat)
{
	Bind(0);

	uint Format = ChooseFormat(InternalFormat);
	uint Type = ChooseType(InternalFormat);

	glTexImage3DEXT(Target, 0, InternalFormat, Width, Height, Depth, 0, Format, Type, pData);

	CheckError();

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
		Texture->SendImage2D(CTexture::TARGET_TEXTURE_2D, Data, 2, 2, NGraphicsKit::FORMAT_RGBA8);
	}

	return Texture;
}
