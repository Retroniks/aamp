// ----------------------------------------------------------------
// File: texture.cpp
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#include <foo/func/image.h>
#include <foo/func/filestream.h>
#include <framework/func/string.h>
#include <framework/opengl/device.h>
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

	SetTarget(ETexture2D);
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
		case 8: return ELuminance8;
		case 24: return ERGB8;
		case 32: return ERGBA8;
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
			return ELuminance;

		case EFormat_RGB8:
		case EFormat_RGB16f:
		case EFormat_RGB32f:
		case EFormat_Compress_RGB_DXT1:
			return ERGB;

		case EFormat_RGBA8:
		case EFormat_RGBA16f:
		case EFormat_RGBA32f:
		case EFormat_Compress_RGBA_DXT3:
		case EFormat_Compress_RGBA_DXT5:
			return ERGBA;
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
			return EFloat;

		default:
			return EUnsignedByte;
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
		case EFormat_Compress_RGB_DXT1:
			return 3;

		case EFormat_RGBA8:
		case EFormat_Compress_RGBA_DXT3:
		case EFormat_Compress_RGBA_DXT5:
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
	m_hTexture = g_pGLDevice->Texture_CreateHandle();
	Bind();

	SetFilter(EFilter_Nearest, EFilter_Nearest);
}

// ----------------------------------------------------------------
// Name:		Create
// Description: Creates an empty 2D texture
// ----------------------------------------------------------------
bool CTexture::Create(int Width, int Height, int Format)
{
	//
	Release();
	m_hTexture = g_pGLDevice->Texture_CreateHandle();
	Bind();

	SetFilter(EFilter_Nearest, EFilter_Nearest);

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

		Release();
		m_hTexture = g_pGLDevice->Texture_CreateHandle();
		Bind();

		SetFilter(EFilter_Nearest, EFilter_Nearest);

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

	Release();
	m_hTexture = g_pGLDevice->Texture_CreateHandle();
	Bind();

	SetFilter(EFilter_Nearest, EFilter_Nearest);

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
	if (g_pGLDevice)
		g_pGLDevice->Texture_DeleteHandle(m_hTexture);

	m_Width = m_Height = 0;
}

// ----------------------------------------------------------------
// Name:		Bind
// Description: None
// ----------------------------------------------------------------
void CTexture::Bind() const
{
	g_pGLDevice->Texture_Bind(m_Target,m_hTexture);
}

// ----------------------------------------------------------------
// Name:		Bind
// Description: None
// ----------------------------------------------------------------
void CTexture::Bind(int Unit) const
{
	g_pGLDevice->Texture_SetActiveUnit(Unit);
	g_pGLDevice->Texture_Bind(m_Target, m_hTexture);
}

// ----------------------------------------------------------------
// Name:		SetFilter
// Description: None
// ----------------------------------------------------------------
void CTexture::SetFilter(int Min, int Mag)
{
	Bind();

	switch (Min)
	{
		case EFilter_Nearest:
			g_pGLDevice->Texture_Parameter(m_Target, ETextureMinFilter, ENearest);
			break;

		case EFilter_Linear:
			g_pGLDevice->Texture_Parameter(m_Target, ETextureMinFilter, ELinear);
			break;

		case EFilter_LinearMipMap:
			g_pGLDevice->Texture_Parameter(m_Target, ETextureMinFilter, ELinearMipMapLinear);
			break;

		default:
			NFoo::DebugBreak();
	}

	switch (Mag)
	{
		case EFilter_Nearest:
			g_pGLDevice->Texture_Parameter(m_Target, ETextureMagFilter, ENearest);
			break;

		case EFilter_Linear:
			g_pGLDevice->Texture_Parameter(m_Target, ETextureMagFilter, ELinear);
			break;

		default:
			NFoo::DebugBreak();
	}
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
			g_pGLDevice->Texture_Parameter(m_Target, ETextureWrapR, ERepeat);
			g_pGLDevice->Texture_Parameter(m_Target, ETextureWrapS, ERepeat);
			g_pGLDevice->Texture_Parameter(m_Target, ETextureWrapT, ERepeat);
			break;

		case EWrap_Clamp:
			g_pGLDevice->Texture_Parameter(m_Target, ETextureWrapR, EClamp);
			g_pGLDevice->Texture_Parameter(m_Target, ETextureWrapS, EClamp);
			g_pGLDevice->Texture_Parameter(m_Target, ETextureWrapT, EClamp);
			break;

		case EWrap_ClampToEdge:
			g_pGLDevice->Texture_Parameter(m_Target, ETextureWrapR, EClampToEdge);
			g_pGLDevice->Texture_Parameter(m_Target, ETextureWrapS, EClampToEdge);
			g_pGLDevice->Texture_Parameter(m_Target, ETextureWrapT, EClampToEdge);
			break;
	}
}

// ----------------------------------------------------------------
// Name:		SendImage2D
// Description: None
// ----------------------------------------------------------------
bool CTexture::SendImage2D(uintr Face, const NFoo::CImage &Image, bool GenMipmaps)
{
	return SendImage2D(Face, Image.Data(), Image.Format().Width(), Image.Format().Height(), ChooseInternalFormat(Image), GenMipmaps);
}

// ----------------------------------------------------------------
// Name:		SendImage2D
// Description: None
// ----------------------------------------------------------------
bool CTexture::SendImage2D(uintr Face, const uint8 *pData, int Width, int Height, int InternalFormat, bool GenMipmaps)
{
	Bind();

	uintr Format = ChooseFormat(InternalFormat);
	uintr Type = ChooseType(InternalFormat);

	if (GenMipmaps)
		g_pGLDevice->Texture_Create2DMipmap(Face, InternalFormat, Format, Type, Width, Height, pData);
	else
		g_pGLDevice->Texture_Create2D(Face, InternalFormat, Format, Type, Width, Height, pData);

	return true;
}

// ----------------------------------------------------------------
// Name:		SendImage3D
// Description: None
// ----------------------------------------------------------------
bool CTexture::SendImage3D(uintr Face, const uint8 *pData, int Width, int Height, int Depth, int InternalFormat)
{
	Bind();

	uintr Format = ChooseFormat(InternalFormat);
	uintr Type = ChooseType(InternalFormat);

	g_pGLDevice->Texture_Create3D(Face, InternalFormat, Format, Type, Width, Height, Depth, pData);

	return true;
}

// ----------------------------------------------------------------
// Name:		BeginRenderTo
// Description: None
// ----------------------------------------------------------------
void CTexture::BeginRenderTo()
{
	g_pGLDevice->PushAttrib(EViewPortBit);
	g_pGLDevice->SetViewportRaw(0, 0, m_Width, m_Height);
}

// ----------------------------------------------------------------
// Name:		EndRenderTo
// Description: None
// ----------------------------------------------------------------
void CTexture::EndRenderTo()
{
	Bind();

	g_pGLDevice->Texture_CopyImage2D(m_Target, ERGB8, 0, 0, m_Width, m_Height);
	g_pGLDevice->PopAttrib();
}

// ----------------------------------------------------------------
// Name:		CopyTo
// Description: None
// ----------------------------------------------------------------
void CTexture::CopyTo(int x, int y, int w, int h)
{
	Bind();

	g_pGLDevice->Texture_CopyImage2D(m_Target, ERGBA8, x, y, w, h);
}
