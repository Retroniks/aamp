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
	m_Target = GL_TEXTURE_2D;
	m_hTexture = 0;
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
// Function:	Create
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
bool CTexture::Create(const CImage &Image, ETexFilter Filter, ETexClamp Clamp)
{
	return Create(Image.GetWidth(), Image.GetHeight(), Image.GetPtr(), ChooseInternalFormat(Image), Filter, Clamp);
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	Create
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
bool CTexture::Create(int Width, int Height, const void *pData, EFmtColor Format, ETexFilter Filter, ETexClamp Clamp)
{
	F_ASSERT(m_hTexture == 0);

	m_Width = Width;
	m_Height = Height;

	glGenTextures(1, &m_hTexture);
	glBindTexture(GL_TEXTURE_2D, m_hTexture);

	SetClamp(Clamp);
	SetFilter(Filter);

	uint glType = ChooseType(Format);
	uint glFormat = ChooseFormat(Format);
	uint glInternalFormat = CRenderDevice::TranslateFmtColor(Format);

	if (Filter == RD_FILTER_TRILINEAR)
		gluBuild2DMipmaps(m_Target, glInternalFormat, Width, Height, glFormat, glType, pData);
	else
		glTexImage2D(m_Target, 0, glInternalFormat, Width, Height, 0, glFormat, glType, pData);

	RD_CHECKERRORS();

	return true;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	Destroy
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
	glActiveTextureARB(GL_TEXTURE0 + 0);
	glBindTexture(m_Target, m_hTexture);

	switch (Filter)
	{
		case RD_FILTER_NEAREST:
			glTexParameteri(m_Target, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
			glTexParameteri(m_Target, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
			break;
		case RD_FILTER_BILINEAR:
			glTexParameteri(m_Target, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
			glTexParameteri(m_Target, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
			break;
		case RD_FILTER_TRILINEAR:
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
		case RD_CLAMP_NOCLAMP:
			glTexParameteri(m_Target, GL_TEXTURE_WRAP_R, GL_REPEAT);
			glTexParameteri(m_Target, GL_TEXTURE_WRAP_S, GL_REPEAT);
			glTexParameteri(m_Target, GL_TEXTURE_WRAP_T, GL_REPEAT);
			break;
		case RD_CLAMP_CLAMPEDGE:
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
// Function:	GetDummyResource
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
TSharedPtr<CTexture> CTexture::GetDummyResource()
{
	static TSharedPtr<CTexture> Texture;

	if (Texture.IsNullPtr())
	{
		int Pixel = 0xFFFF8080;
		int pData[4] = { Pixel, Pixel, Pixel, Pixel };

		Texture = TSharedPtr<CTexture>(new CTexture);
		Texture->Create(2, 2, pData, RD_FMT_RGBA8, RD_FILTER_NEAREST, RD_CLAMP_NOCLAMP);
	}

	return Texture;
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
