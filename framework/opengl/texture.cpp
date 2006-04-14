// ----------------------------------------------------------------
// File: texture.cpp
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#include <foo/func/image.h>
#include <foo/func/filestream.h>
#include <framework/func/string.h>
#include "texture.h"

using namespace NFramework;

// ----------------------------------------------------------------
// Name:		None
// Description: None
// ----------------------------------------------------------------
CTexture::CTexture()
{
	m_Width = m_Height = 0;
	m_hTexture = 0;

	SetTarget(ETarget_Texture2D);
}

// ----------------------------------------------------------------
// Name:		None
// Description: None
// ----------------------------------------------------------------
CTexture::~CTexture()
{
	Release();
}

// ----------------------------------------------------------------
// Name:		None
// Description: None
// ----------------------------------------------------------------
void CTexture::SetTarget(uintr Target)
{
	m_Target = Target;
}

// ----------------------------------------------------------------
// Name:		ChooseInternalFormat
// Description: None
// ----------------------------------------------------------------
uintr CTexture::ChooseInternalFormat(const NFoo::CImage &Image)
{
	switch (Image.Format().BPP())
	{
		case 8: return GL_LUMINANCE8;
		case 24: return GL_RGB8;
		case 32: return GL_RGBA8;
	}

	NFoo::DebugBreak();
	return 0;
}

// ----------------------------------------------------------------
// Name:		ChooseFormat
// Description: None
// ----------------------------------------------------------------
uintr CTexture::ChooseFormat(int InternalFormat)
{
	switch (InternalFormat)
	{
		case EFormat_Luminance8:
		case EFormat_Luminance16f:
		case EFormat_Luminance32f:
			return GL_LUMINANCE;

		case EFormat_RGB8:
		case EFormat_RGB16f:
		case EFormat_RGB32f:
//		case EFormat_Compress_RGB_DXT1:
			return GL_RGB;

		case EFormat_RGBA8:
		case EFormat_RGBA16f:
		case EFormat_RGBA32f:
//		case EFormat_Compress_RGBA_DXT3:
//		case EFormat_Compress_RGBA_DXT5:
			return GL_RGBA;
	}

	NFoo::DebugBreak();
	return 0;
}

// ----------------------------------------------------------------
// Name:		ChooseType
// Description: None
// ----------------------------------------------------------------
uintr CTexture::ChooseType(int InternalFormat)
{
	switch (InternalFormat)
	{
		case EFormat_Luminance16f:
		case EFormat_Luminance32f:
			return GL_FLOAT;

		default:
			return GL_UNSIGNED_BYTE;
	}

	NFoo::DebugBreak();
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
		case EFormat_Luminance8:
			return 1;

		case EFormat_Luminance16f:
		case EFormat_Luminance32f:
			return 4;

		case EFormat_RGB8:
//		case EFormat_Compress_RGB_DXT1:
			return 3;

		case EFormat_RGBA8:
//		case EFormat_Compress_RGBA_DXT3:
//		case EFormat_Compress_RGBA_DXT5:
			return 4;
	}

	NFoo::DebugBreak();
	return 0;
}

// ----------------------------------------------------------------
// Name:		Create
// Description: None
// ----------------------------------------------------------------
void CTexture::Create()
{
	Release();
	glGenTextures(1, &m_hTexture);
	Bind();

	NOpenGL::CheckError();
}

// ----------------------------------------------------------------
// Name:		Create
// Description: Creates an empty 2D texture
// ----------------------------------------------------------------
bool CTexture::Create(int Width, int Height, int Format)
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
bool CTexture::Create(NFoo::CInputStream &rStream, bool GenMipmaps)
{
	NFoo::CImage Image;

	if (rStream.IsReady() && Image.Load(rStream))
	{
		// BGR -> RGB
		uint32 Channels = Image.Format().Channels();

		if (((Channels >> 24) & 0xFF) == NFoo::CImage::EChannel_B && 
			((Channels >> 16) & 0xFF) == NFoo::CImage::EChannel_G &&
			((Channels >> 8) & 0xFF)  == NFoo::CImage::EChannel_R)
		{
			if (Image.Format().NumChannels() == 3)
			{
				NFoo::CImage::CFormat Format;
				Format.SetType(NFoo::CImage::EType_Channels);
				Format.SetChannels(NFoo::CImage::EColorSpace_RGB, NFoo::CImage::EChannel_R, NFoo::CImage::EChannel_G, NFoo::CImage::EChannel_B);
				Format.SetChannelDepths(8,8,8);
	
				Image.Convert(Format);
			}
			else if (Image.Format().NumChannels() == 4)
			{
				NFoo::CImage::CFormat Format;
				Format.SetType(NFoo::CImage::EType_Channels);
				Format.SetChannels(NFoo::CImage::EColorSpace_RGB, NFoo::CImage::EChannel_R, NFoo::CImage::EChannel_G, NFoo::CImage::EChannel_B, NFoo::CImage::EChannel_A);
				Format.SetChannelDepths(8,8,8,8);
	
				Image.Convert(Format);
			}
		}

		Create();

		m_Width = Image.Format().Width();
		m_Height = Image.Format().Height();

		if (!SendImage2D(m_Target, Image, GenMipmaps))
			return false;
	}
	else
		return false;

	return true;
}

// ----------------------------------------------------------------
// Name:		Create
// Description: None
// ----------------------------------------------------------------
bool CTexture::Create(const NFoo::CImage &Image, bool GenMipmaps)
{
	NFoo::CImage ImageCopy = Image;

	// BGR -> RGB
	uint32 Channels = Image.Format().Channels();

	if (((Channels >> 24) & 0xFF) == NFoo::CImage::EChannel_B && 
		((Channels >> 16) & 0xFF) == NFoo::CImage::EChannel_G &&
		((Channels >> 8) & 0xFF)  == NFoo::CImage::EChannel_R)
	{
		if (Image.Format().NumChannels() == 3)
		{
			NFoo::CImage::CFormat Format;
			Format.SetType(NFoo::CImage::EType_Channels);
			Format.SetChannels(NFoo::CImage::EColorSpace_RGB, NFoo::CImage::EChannel_R, NFoo::CImage::EChannel_G, NFoo::CImage::EChannel_B);
			Format.SetChannelDepths(8,8,8);

			ImageCopy.Convert(Format);
		}
		else if (Image.Format().NumChannels() == 4)
		{
			NFoo::CImage::CFormat Format;
			Format.SetType(NFoo::CImage::EType_Channels);
			Format.SetChannels(NFoo::CImage::EColorSpace_RGB, NFoo::CImage::EChannel_R, NFoo::CImage::EChannel_G, NFoo::CImage::EChannel_B, NFoo::CImage::EChannel_A);
			Format.SetChannelDepths(8,8,8,8);

			ImageCopy.Convert(Format);
		}
	}

	Create();

	m_Width  = Image.Format().Width();
	m_Height = Image.Format().Height();

	if (!SendImage2D(m_Target, ImageCopy.Data(), m_Width, m_Height, ChooseInternalFormat(Image), GenMipmaps))
		false;

	return true;
}

// ----------------------------------------------------------------
// Name:		Create
// Description: None
// ----------------------------------------------------------------
bool CTexture::Create(const CString &Filename, bool GenMipmaps)
{
	NFoo::CFileReader File(Filename.GetPointer());

	return Create(File, GenMipmaps);
}

// ----------------------------------------------------------------
// Name:		Release
// Description: None
// ----------------------------------------------------------------
void CTexture::Release()
{
	glDeleteTextures(1, &m_hTexture);

	m_Width = m_Height = 0;
}

// ----------------------------------------------------------------
// Name:		Bind
// Description: None
// ----------------------------------------------------------------
void CTexture::Bind() const
{
	glBindTexture(m_Target, m_hTexture);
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
void CTexture::SetFilter(int Min, int Mag)
{
	Bind();

	glTexParameteri(m_Target, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
	glTexParameteri(m_Target, GL_TEXTURE_MAG_FILTER, GL_NEAREST);

	NOpenGL::CheckError();

	return;

	switch (Min)
	{
		case EFilter_Nearest:
			glTexParameteri(m_Target, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
			break;

		case EFilter_Linear:
			glTexParameteri(m_Target, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
			break;

		case EFilter_LinearMipMap:
			glTexParameteri(m_Target, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
			break;

		default:
			NFoo::DebugBreak();
	}

	switch (Mag)
	{
		case EFilter_Nearest:
			glTexParameteri(m_Target, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
			break;

		case EFilter_Linear:
			glTexParameteri(m_Target, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
			break;

		default:
			NFoo::DebugBreak();
	}

	NOpenGL::CheckError();
}

// ----------------------------------------------------------------
// Name:		SetWrap
// Description: None
// ----------------------------------------------------------------
void CTexture::SetWrap(int Wrap)
{
	Bind();

	switch (Wrap)
	{
		case EWrap_Repeat:
			glTexParameteri(m_Target, GL_TEXTURE_WRAP_R, GL_REPEAT);
			glTexParameteri(m_Target, GL_TEXTURE_WRAP_S, GL_REPEAT);
			glTexParameteri(m_Target, GL_TEXTURE_WRAP_T, GL_REPEAT);
			break;

		case EWrap_Clamp:
			glTexParameteri(m_Target, GL_TEXTURE_WRAP_R, GL_CLAMP);
			glTexParameteri(m_Target, GL_TEXTURE_WRAP_S, GL_CLAMP);
			glTexParameteri(m_Target, GL_TEXTURE_WRAP_T, GL_CLAMP);
			break;

		case EWrap_ClampToEdge:
			glTexParameteri(m_Target, GL_TEXTURE_WRAP_R, GL_CLAMP_TO_EDGE);
			glTexParameteri(m_Target, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
			glTexParameteri(m_Target, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
			break;
	}

	NOpenGL::CheckError();
}

// ----------------------------------------------------------------
// Name:		SendImage2D
// Description: None
// ----------------------------------------------------------------
bool CTexture::SendImage2D(uintr Target, const NFoo::CImage &Image, bool GenMipmaps)
{
	return SendImage2D(Target, Image.Data(), Image.Format().Width(), Image.Format().Height(), ChooseInternalFormat(Image), GenMipmaps);
}

// ----------------------------------------------------------------
// Name:		SendImage2D
// Description: None
// ----------------------------------------------------------------
bool CTexture::SendImage2D(uintr Target, const uint8 *pData, int Width, int Height, int InternalFormat, bool GenMipmaps)
{
	Bind();

	Assert(Target == ETarget_TextureRect);

	uintr Format = ChooseFormat(InternalFormat);
	uintr Type = ChooseType(InternalFormat);

	if (GenMipmaps)
		gluBuild2DMipmaps(Target, InternalFormat, Width, Height, Format, Type, pData);
	else
		glTexImage2D(Target, 0, InternalFormat, Width, Height, 0, Format, Type, pData);

	NOpenGL::CheckError();

	return true;
}

// ----------------------------------------------------------------
// Name:		SendImage3D
// Description: None
// ----------------------------------------------------------------
bool CTexture::SendImage3D(uintr Target, const uint8 *pData, int Width, int Height, int Depth, int InternalFormat)
{
	Bind();

	uintr Format = ChooseFormat(InternalFormat);
	uintr Type = ChooseType(InternalFormat);

	glTexImage3DEXT(Target, 0, InternalFormat, Width, Height, Depth, 0, Format, Type, pData);

	NOpenGL::CheckError();

	return true;
}

// ----------------------------------------------------------------
// Name:		CopyTo
// Description: None
// ----------------------------------------------------------------
void CTexture::CopyTo(int x, int y, int w, int h)
{
	Bind();

	glCopyTexImage2D(m_Target, 0, GL_RGBA8, x, y, w, h, 0);
}
