// ----------------------------------------------------------------
// File: texture.cpp
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#include <glew/glew.h>

#include <framework/base/file.h>
#include <framework/base/system.h>
#include <framework/base/string.h>
#include <framework/base/resourcefactory.h>
#include "graphicsdevice.h"
#include "texture.h"
#include "image.h"

using namespace NFramework;
using namespace NGraphics;

DEFINE_RESOURCE_CLASS(CTexture);

// ----------------------------------------------------------------
// Name:		None
// Description: None
// ----------------------------------------------------------------
CTexture::CTexture()
{
	m_Width = m_Height = 0;
	m_hTexture = 0;

	SetTarget(TARGET_TEXTURE_2D);
}

// ----------------------------------------------------------------
// Name:		None
// Description: None
// ----------------------------------------------------------------
CTexture::~CTexture()
{
	Destroy();
}

// ----------------------------------------------------------------
// Name:		None
// Description: None
// ----------------------------------------------------------------
void CTexture::SetTarget(uint Target)
{
	m_Target = Target;
}

// ----------------------------------------------------------------
// Name:		ChooseInternalFormat
// Description: None
// ----------------------------------------------------------------
EColorFormat CTexture::ChooseInternalFormat(const CImage &Image)
{
	switch (Image.GetBitsPerPixel())
	{
		case 8: return FORMAT_LUMINANCE8;
		case 16: return FORMAT_RGB8;
		case 24: return FORMAT_RGB8;
		case 32: return FORMAT_RGBA8;
	}

	DebugBreak();
	return FORMAT_UNDEFINED;
}

// ----------------------------------------------------------------
// Name:		ChooseFormat
// Description: None
// ----------------------------------------------------------------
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

	DebugBreak();
	return 0;
}

// ----------------------------------------------------------------
// Name:		ChooseType
// Description: None
// ----------------------------------------------------------------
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

	DebugBreak();
	return 0;
}

// ----------------------------------------------------------------
// Name:		GetBytesPerPixelFromFormat
// Description: None
// ----------------------------------------------------------------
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

	DebugBreak();
	return 0;
}

// ----------------------------------------------------------------
// Name:		Create
// Description: None
// ----------------------------------------------------------------
void CTexture::Create()
{
	Destroy();
	glGenTextures(1, &m_hTexture);
	Bind(0);

	SetWrap(WRAP_REPEAT);
	SetFilter(FILTER_NEAREST, FILTER_NEAREST);

	CheckError();
}

// ----------------------------------------------------------------
// Name:		Create
// Description: Creates an empty 2D texture
// ----------------------------------------------------------------
bool CTexture::Create(int Width, int Height, EColorFormat Format)
{
	Create();

	m_Width = Width;
	m_Height = Height;

	if (!SendImage2D(m_Target, 0, m_Width, m_Height, Format, false))
		return false;

	return true;
}

// ----------------------------------------------------------------
// Name:		Create
// Description: None
// ----------------------------------------------------------------
bool CTexture::Create(CInputStream &rStream, bool GenMipmaps)
{
	CImage Image;

	if (rStream.IsReady() && Image.Load(rStream))
	{
		Create();

		m_Width = Image.GetWidth();
		m_Height = Image.GetHeight();

		if (!SendImage2D(m_Target, Image, GenMipmaps))
			return false;

		if (GenMipmaps)
			SetFilter(FILTER_LINEAR_MIPMAP, FILTER_LINEAR);
		else
			SetFilter(FILTER_LINEAR, FILTER_LINEAR);
	}
	else
		return false;

	return true;
}

// ----------------------------------------------------------------
// Name:		Create
// Description: None
// ----------------------------------------------------------------
bool CTexture::Create(const CImage &Image, bool GenMipmaps)
{
	Create();

	m_Width = Image.GetWidth();
	m_Height = Image.GetHeight();

	if (!SendImage2D(m_Target, Image.GetPointer(), m_Width, m_Height, ChooseInternalFormat(Image), GenMipmaps))
		false;

	if (GenMipmaps)
		SetFilter(FILTER_LINEAR_MIPMAP, FILTER_LINEAR);
	else
		SetFilter(FILTER_LINEAR, FILTER_LINEAR);

	return true;
}

// ----------------------------------------------------------------
// Name:		Create
// Description: None
// ----------------------------------------------------------------
bool CTexture::Create(const CString &Filename, bool GenMipmaps)
{
	CFileReader File(Filename.GetPointer());

	return Create(File, GenMipmaps);
}

// ----------------------------------------------------------------
// Name:		Release
// Description: None
// ----------------------------------------------------------------
void CTexture::Destroy()
{
	if (m_hTexture)
		glDeleteTextures(1, &m_hTexture);

	m_Width = m_Height = 0;
}

// ----------------------------------------------------------------
// Name:		Bind
// Description: None
// ----------------------------------------------------------------
void CTexture::Bind(int Unit) const
{
	glActiveTextureARB(GL_TEXTURE0 + Unit);
	glBindTexture(m_Target, m_hTexture);
}

// ----------------------------------------------------------------
// Name:		SetFilter
// Description: None
// ----------------------------------------------------------------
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
			DebugBreak();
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
			DebugBreak();
	}

	CheckError();
}

// ----------------------------------------------------------------
// Name:		SetWrap
// Description: None
// ----------------------------------------------------------------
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
			DebugBreak();
	}

	CheckError();
}

// ----------------------------------------------------------------
// Name:		SendImage2D
// Description: None
// ----------------------------------------------------------------
bool CTexture::SendImage2D(uint Target, const CImage &Image, bool GenMipmaps)
{
	return SendImage2D(Target, Image.GetPointer(), Image.GetWidth(), Image.GetHeight(), ChooseInternalFormat(Image), GenMipmaps);
}

// ----------------------------------------------------------------
// Name:		SendImage2D
// Description: None
// ----------------------------------------------------------------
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

// ----------------------------------------------------------------
// Name:		SendImage3D
// Description: None
// ----------------------------------------------------------------
bool CTexture::SendImage3D(uint Target, const void *pData, int Width, int Height, int Depth, EColorFormat InternalFormat)
{
	Bind(0);

	uint Format = ChooseFormat(InternalFormat);
	uint Type = ChooseType(InternalFormat);

	glTexImage3DEXT(Target, 0, InternalFormat, Width, Height, Depth, 0, Format, Type, pData);

	CheckError();

	return true;
}

// ----------------------------------------------------------------
// Name:		GetFallbackTexture
// Description: None
// ----------------------------------------------------------------
TSharedPtr<CTexture> CTexture::GetFallbackTexture()
{
	static TSharedPtr<CTexture> Texture;

	if (!Texture)
	{
		int Pixel = 0xFFFF8080;
		int Data[4] = { Pixel, Pixel, Pixel, Pixel };

		Texture = TSharedPtr<CTexture>(new CTexture);
		Texture->Create();
		Texture->SendImage2D(CTexture::TARGET_TEXTURE_2D, Data, 2, 2, NGraphics::FORMAT_RGBA8);
	}

	return Texture;
}

// ----------------------------------------------------------------
// Name:		CreateDepthCopy
// Description: None
// ----------------------------------------------------------------
bool NFramework::CTexture::CreateDepthCopy(int Width, int Height, NGraphics::EDepthFormat Format)
{
	Create();
	Bind(0);

	m_Width = Width;
	m_Height = Height;

	int Format2 = GL_DEPTH_COMPONENT32;

//	glReadBuffer(GL_DEPTH_ATTACHMENT_EXT);

	glTexParameteri(GL_TEXTURE_2D, GL_DEPTH_TEXTURE_MODE_ARB, GL_LUMINANCE);
	glTexImage2D(GL_TEXTURE_2D, 0, Format2, Width, Height, 0, GL_DEPTH_COMPONENT, GL_UNSIGNED_BYTE, 0x0);
	glCopyTexImage2D(GL_TEXTURE_2D, 0, Format2, 0, 0, Width, Height, 0);

	glReadBuffer(GL_COLOR_ATTACHMENT0_EXT);

	return true;
}
