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
void CTexture::SetTarget(uintr _Target)
{
	m_Target = _Target;
}

// ----------------------------------------------------------------
// Name:		ChooseInternalFormat
// Description: None
// ----------------------------------------------------------------
uintr CTexture::ChooseInternalFormat(const NFoo::CImage &_Image)
{
	switch (_Image.Format().BPP())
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
uintr CTexture::ChooseFormat(int _InternalFormat)
{
	switch (_InternalFormat)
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
uintr CTexture::ChooseType(int _InternalFormat)
{
	switch (_InternalFormat)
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
int CTexture::GetBytesPerPixelFromFormat(int _Format)
{
	NFoo::DebugBreak();

	switch (_Format)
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

	SetMinFilter(EFilter_Nearest);
	SetMagFilter(EFilter_Nearest);
}

// ----------------------------------------------------------------
// Name:		Create
// Description: Creates an empty 2D texture
// ----------------------------------------------------------------
bool CTexture::Create(int _Width,int _Height,int _Format)
{
	//
	Release();
	m_hTexture = g_pGLDevice->Texture_CreateHandle();
	Bind();

	SetMinFilter(EFilter_Nearest);
	SetMagFilter(EFilter_Nearest);

	m_Width = _Width;
	m_Height = _Height;

	//
	uint8 *pTemp = new uint8 [(uint32)m_Width * (uint32)m_Height * (uint32)GetBytesPerPixelFromFormat(_Format)]; // FIXME

	if (!SendImage2D(m_Target, pTemp, m_Width, m_Height, _Format, false))
		return false;

	delete [] pTemp;

	return true;
}

#include <foo/func/filestream.h>
// ----------------------------------------------------------------
// Name:		Create
// Description: None
// ----------------------------------------------------------------
bool CTexture::Create(NFoo::CInputStream &_rStream, bool _GenMipmaps)
{
	NFoo::CImage Image;

	if (_rStream.IsReady() && Image.Load(_rStream))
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

		SetMinFilter(EFilter_Nearest);
		SetMagFilter(EFilter_Nearest);

		m_Width = Image.Format().Width();
		m_Height = Image.Format().Height();

		if (!SendImage2D(m_Target, Image, _GenMipmaps))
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
bool CTexture::Create(const NFoo::CImage &_Image, bool _GenMipmaps)
{
	NFoo::CImage Image = _Image;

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

	SetMinFilter(EFilter_Nearest);
	SetMagFilter(EFilter_Nearest);

	m_Width  = _Image.Format().Width();
	m_Height = _Image.Format().Height();

	if (!SendImage2D(m_Target, Image.Data(), Image.Format().Width(), Image.Format().Height(), ChooseInternalFormat(Image), _GenMipmaps))
		false;

	return true;
}

// ----------------------------------------------------------------
// Name:		Create
// Description: None
// ----------------------------------------------------------------
bool CTexture::Create(const CString &_Filename, bool _GenMipmaps)
{
	return Create(NFoo::CFileReader(_Filename.CStr()), _GenMipmaps);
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
void CTexture::Bind(int _Unit) const
{
	g_pGLDevice->Texture_SetActiveUnit(_Unit);
	g_pGLDevice->Texture_Bind(m_Target,m_hTexture);
}

// ----------------------------------------------------------------
// Name:		SetMinFilter
// Description: None
// ----------------------------------------------------------------
void CTexture::SetMinFilter(int _Filter)
{
	Bind();

	switch (_Filter)
	{
		case EFilter_Nearest:
			g_pGLDevice->Texture_Parameter(m_Target,ETextureMinFilter,ENearest);
			break;

		case EFilter_Linear:
			g_pGLDevice->Texture_Parameter(m_Target,ETextureMinFilter,ELinear);
			break;

		case EFilter_LinearMipMap:
			g_pGLDevice->Texture_Parameter(m_Target,ETextureMinFilter,ELinearMipMapLinear);
			break;
	}
}

// ----------------------------------------------------------------
// Name:		SetMagFilter
// Description: None
// ----------------------------------------------------------------
void CTexture::SetMagFilter(int _Filter)
{
	Bind();

	switch (_Filter)
	{
		case EFilter_Nearest:
			g_pGLDevice->Texture_Parameter(m_Target,ETextureMagFilter,ENearest);
			break;

		case EFilter_Linear:
			g_pGLDevice->Texture_Parameter(m_Target,ETextureMagFilter,ELinear);
			break;
	}
}

// ----------------------------------------------------------------
// Name:		SetWrap
// Description: None
// ----------------------------------------------------------------
void CTexture::SetWrap(int _Wrap)
{
	Bind();

	switch (_Wrap)
	{
		case EWrap_Repeat:
			g_pGLDevice->Texture_Parameter(m_Target,ETextureWrapR,ERepeat);
			g_pGLDevice->Texture_Parameter(m_Target,ETextureWrapS,ERepeat);
			g_pGLDevice->Texture_Parameter(m_Target,ETextureWrapT,ERepeat);
			break;

		case EWrap_Clamp:
			g_pGLDevice->Texture_Parameter(m_Target,ETextureWrapR,EClamp);
			g_pGLDevice->Texture_Parameter(m_Target,ETextureWrapS,EClamp);
			g_pGLDevice->Texture_Parameter(m_Target,ETextureWrapT,EClamp);
			break;

		case EWrap_ClampToEdge:
			g_pGLDevice->Texture_Parameter(m_Target,ETextureWrapR,EClampToEdge);
			g_pGLDevice->Texture_Parameter(m_Target,ETextureWrapS,EClampToEdge);
			g_pGLDevice->Texture_Parameter(m_Target,ETextureWrapT,EClampToEdge);
			break;
	}
}

// ----------------------------------------------------------------
// Name:		SendImage2D
// Description: None
// ----------------------------------------------------------------
bool CTexture::SendImage2D(uintr _Face, const NFoo::CImage &_Image, bool _GenMipmaps)
{
	return SendImage2D(_Face, _Image.Data(), _Image.Format().Width(), _Image.Format().Height(), ChooseInternalFormat(_Image), _GenMipmaps);
}

// ----------------------------------------------------------------
// Name:		SendImage2D
// Description: None
// ----------------------------------------------------------------
bool CTexture::SendImage2D(uintr _Face, const uint8 *_pData, int _Width, int _Height, int _InternalFormat, bool _GenMipmaps)
{
	Bind();

	uintr Format = ChooseFormat(_InternalFormat);
	uintr Type = ChooseType(_InternalFormat);

	if (_GenMipmaps)
		g_pGLDevice->Texture_Create2DMipmap(_Face, _InternalFormat, Format, Type, _Width, _Height, _pData);
	else
		g_pGLDevice->Texture_Create2D(_Face, _InternalFormat, Format, Type, _Width, _Height, _pData);

	return true;
}

// ----------------------------------------------------------------
// Name:		SendImage3D
// Description: None
// ----------------------------------------------------------------
bool CTexture::SendImage3D(uintr _Face, const uint8 *_pData, int _Width, int _Height, int _Depth, int _InternalFormat)
{
	Bind();

	uintr Format = ChooseFormat(_InternalFormat);
	uintr Type = ChooseType(_InternalFormat);

	g_pGLDevice->Texture_Create3D(_Face, _InternalFormat, Format, Type, _Width, _Height, _Depth, _pData);

	return true;
}

// ----------------------------------------------------------------
// Name:		BeginRenderTo
// Description: None
// ----------------------------------------------------------------
void CTexture::BeginRenderTo()
{
	g_pGLDevice->PushAttrib(EViewPortBit);
	g_pGLDevice->SetViewportRaw(0,0,m_Width,m_Height);
}

// ----------------------------------------------------------------
// Name:		EndRenderTo
// Description: None
// ----------------------------------------------------------------
void CTexture::EndRenderTo()
{
	Bind();

	g_pGLDevice->Texture_CopyImage2D(ERGB8,0,0,m_Width,m_Height);
	g_pGLDevice->PopAttrib();
}

// ----------------------------------------------------------------
// Name:		CopyTo
// Description: None
// ----------------------------------------------------------------
void CTexture::CopyTo(int _x,int _y,int _w,int _h)
{
	Bind();

	g_pGLDevice->Texture_CopyImage2D(ERGB8,_x,_y,_w,_h);
}
