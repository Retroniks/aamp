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
#include <framework/render/renderdevice.h>
#include <framework/render/texture.h>
#include <framework/render/image.h>

using namespace NFramework;

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	CTexture
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
CTexture::CTexture()
{
	m_bOwner = true;
	m_glTexture = 0;
	m_glTarget = GL_TEXTURE_2D;
	m_Width = m_Height = 0;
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
bool NFramework::CTexture::Create(const CString &Filename, ETexFilter Filter, ETexClamp Clamp)
{
	CImage Image;
	CBufferedFileReader FileStream(Filename);

	if (Image.Load(FileStream))
		return Create(Image, Filter, Clamp);

	return false;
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
	F_ASSERT(m_glTexture == 0);

	m_Width = Width;
	m_Height = Height;

	glGenTextures(1, &m_glTexture);
	glBindTexture(m_glTarget, m_glTexture);

	SetClamp(Clamp);
	SetFilter(Filter);

	uint glType = ChooseType(Format);
	uint glFormat = ChooseFormat(Format);
	uint glInternalFormat = CRenderDevice::TranslateFmtColor(Format);

	if (Filter == RD_FILTER_TRILINEAR)
		gluBuild2DMipmaps(m_glTarget, glInternalFormat, Width, Height, glFormat, glType, pData);
	else
		glTexImage2D(m_glTarget, 0, glInternalFormat, Width, Height, 0, glFormat, glType, pData);

	RD_CHECKERRORS();

	return true;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	Destroy
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void CTexture::Destroy()
{
	if (m_bOwner && m_glTexture)
		glDeleteTextures(1, &m_glTexture);

	m_Width = m_Height = 0;
	m_glTexture = 0;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	SetFilter
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void CTexture::SetFilter(ETexFilter Filter)
{
	glActiveTexture(GL_TEXTURE0);
	glBindTexture(m_glTarget, m_glTexture);

	switch (Filter)
	{
		case RD_FILTER_NEAREST:
			glTexParameteri(m_glTarget, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
			glTexParameteri(m_glTarget, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
			break;
		case RD_FILTER_BILINEAR:
			glTexParameteri(m_glTarget, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
			glTexParameteri(m_glTarget, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
			break;
		case RD_FILTER_TRILINEAR:
			glTexParameteri(m_glTarget, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
			glTexParameteri(m_glTarget, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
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
	glActiveTexture(GL_TEXTURE0);
	glBindTexture(m_glTarget, m_glTexture);

	switch (Clamp)
	{
		case RD_CLAMP_NONE:
			glTexParameteri(m_glTarget, GL_TEXTURE_WRAP_R, GL_REPEAT);
			glTexParameteri(m_glTarget, GL_TEXTURE_WRAP_S, GL_REPEAT);
			glTexParameteri(m_glTarget, GL_TEXTURE_WRAP_T, GL_REPEAT);
			break;
		case RD_CLAMP_EDGE:
			glTexParameteri(m_glTarget, GL_TEXTURE_WRAP_R, GL_CLAMP_TO_EDGE);
			glTexParameteri(m_glTarget, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
			glTexParameteri(m_glTarget, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
			break;
		default:
			F_BREAKPOINT();
	}

	RD_CHECKERRORS();
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	GetPlaceholder
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
TSharedPtr<CTexture> CTexture::GetPlaceholder()
{
	static TSharedPtr<CTexture> Texture;

	if (Texture.IsNullPtr())
	{
		int Pixel = 0xFFFF8080;
		int pData[4] = { Pixel, Pixel, Pixel, Pixel };

		Texture = TSharedPtr<CTexture>(new CTexture);
		Texture->Create(2, 2, pData, RD_FMT_RGBA8, RD_FILTER_NEAREST, RD_CLAMP_NONE);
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
		case 8: return RD_FMT_R8;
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
		case RD_FMT_R8:
		case RD_FMT_R16F:
		case RD_FMT_R32F:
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
		case RD_FMT_R16F:
		case RD_FMT_R32F:
			return GL_FLOAT;

		default:
			return GL_UNSIGNED_BYTE;
	}

	F_BREAKPOINT();
	return 0;
}
