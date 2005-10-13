// ----------------------------------------------------------------
// File: resourceserver.cpp
//
// (C) Markus Buretorp
// ----------------------------------------------------------------

#include <foo/func/image.h>
#include <foo/func/filestream.h>
#include <framework/base/log.h>
#include <framework/opengl/device.h>
#include <framework/opengl/texture.h>
#include <framework/sound/sample/sample.h>
#include "resourceserver.h"

using namespace NFramework;

MACRO_INIT_INSTANCE_PTR;

// ----------------------------------------------------------------
// Name:		None
// Description: None
// ----------------------------------------------------------------
CResourceServer::CResourceServer()
{
	m_MaxTextureSize = 0;
}

// ----------------------------------------------------------------
// Name:		None
// Description: None
// ----------------------------------------------------------------
CResourceServer::~CResourceServer()
{
	ReleaseAllTextures();
	ReleaseAllSounds();
}

// ----------------------------------------------------------------
// Name:		NeedPostProcessing
// Description: None
// ----------------------------------------------------------------
bool CResourceServer::NeedPostProcessing(const NFoo::CImage &_Image) const
{
	return m_MaxTextureSize > 0 && (_Image.Format().Width() > m_MaxTextureSize || _Image.Format().Height() > m_MaxTextureSize);
}

// ----------------------------------------------------------------
// Name:		DoPostProcessing
// Description: None
// ----------------------------------------------------------------
NFoo::CImage CResourceServer::DoPostProcessing(const NFoo::CImage &_Image)
{
	/*
	int w = _Image.Format().Width();
	int h = _Image.Format().Height();

	fp32 Scale = 1.0f;

	if (w > h && w > m_MaxTextureSize)
		Scale = (fp32)m_MaxTextureSize / (fp32)w;
	else if (h > m_MaxTextureSize) 
		Scale = (fp32)m_MaxTextureSize / (fp32)h;

	return _Image.Scale(w * Scale + 0.5f, w * Scale + 0.5f);
	*/

	return _Image;
}

// ----------------------------------------------------------------
// Name:		Create2DTexture
// Description: None
// ----------------------------------------------------------------
CTexture* CResourceServer::Create2DTexture(const CString &_Name, const NFoo::CImage &_Image, bool _GenMipmaps)
{
	for (int i = 0; i < m_Textures.Length(); i++)
		if (_Name == m_Textures[i].m_Name)
			return m_Textures[i].m_pTexture;

	STexture Texture;
	Texture.m_Name = _Name;
	Texture.m_pTexture = new CTexture();

	if (NeedPostProcessing(_Image))
		Texture.m_pTexture->Create(DoPostProcessing(_Image), _GenMipmaps);
	else
		Texture.m_pTexture->Create(_Image, _GenMipmaps);

	m_Textures.InsertLast(Texture);

	return Texture.m_pTexture;
}

// ----------------------------------------------------------------
// Name:		Create2DTexture
// Description: None
// ----------------------------------------------------------------
CTexture* CResourceServer::Create2DTexture(const CString &_Name, NFoo::CInputStream &_rStream, bool _GenMipmaps)
{
	NFoo::CImage Image;

	if (!Image.Load(_rStream))
		return false;

	return Create2DTexture(_Name, Image, _GenMipmaps);
}

// ----------------------------------------------------------------
// Name:		Create2DTexture
// Description: None
// ----------------------------------------------------------------
CTexture* CResourceServer::Create2DTexture(const CString &_Name, const CString &_Filename, bool _GenMipmaps)
{
	NFoo::CFileReader File(_Filename.CStr());

	return Create2DTexture(_Name, File, _GenMipmaps);
}

// ----------------------------------------------------------------
// Name:		CreateCubeTexture
// Description: None
// ----------------------------------------------------------------
CTexture* CResourceServer::CreateCubeTexture(const CString &_Name, const CString _aFilenames[6], bool _GenMipmaps)
{
	NFoo::CImage Images[6];

	for (int i = 0; i < 6; i++)
	{
		NFoo::CFileReader File(_aFilenames[i].CStr());

		if (!Images[i].Load(File))
			return 0x0;
	}

	return CreateCubeTexture(_Name, Images, _GenMipmaps);
}

// ----------------------------------------------------------------
// Name:		CreateCubeTexture
// Description: None
// ----------------------------------------------------------------
CTexture* CResourceServer::CreateCubeTexture(const CString &_Name, const NFoo::CImage *_pImages, bool _GenMipmaps)
{
	for (int i = 0; i < m_Textures.Length(); i++)
		if (_Name == m_Textures[i].m_Name)
			return m_Textures[i].m_pTexture;

	STexture Texture;
	Texture.m_Name = _Name;
	Texture.m_pTexture = new CTexture;
	Texture.m_pTexture->SetTarget(ETextureCubeMap);
	Texture.m_pTexture->Create();

	for (int i = 0; i < 6; i++)
		Texture.m_pTexture->SendImage2D(ETextureCubeMapPosX + i, _pImages[i], _GenMipmaps);

	m_Textures.InsertLast(Texture);

	return Texture.m_pTexture;
}

// ----------------------------------------------------------------
// Name:		CreateAnimTexture
// Description: None
// ----------------------------------------------------------------
CAnimatedTexture* CResourceServer::CreateAnimTexture(const CString &_Name, const TVector<CString> _Filenames, bool _GenMipmaps)
{
	for (int i = 0; i < m_AnimatedTextures.Length(); i++)
		if (_Name == m_AnimatedTextures[i].m_Name)
			return m_AnimatedTextures[i].m_pTexture;

	SAnimTexture Texture;
	Texture.m_Name = _Name;
	Texture.m_pTexture = new CAnimatedTexture;

	for (int i = 0; i < _Filenames.Length(); i++)
	{
		CTexture *pTex = Create2DTexture(_Filenames[i], _Filenames[i], _GenMipmaps);

		if (!pTex)
		{
			SafeDelete(Texture.m_pTexture);
			return 0x0;
		}

		pTex->SetFilter(CTexture::EFilter_LinearMipMap, CTexture::EFilter_Linear);

		Texture.m_pTexture->AddFrame(pTex);
	}

	m_AnimatedTextures.InsertLast(Texture);

	return Texture.m_pTexture;
}

// ----------------------------------------------------------------
// Name:		RegisterTexture
// Description: None
// ----------------------------------------------------------------
bool CResourceServer::RegisterTexture(const CString &_Name, CTexture *_pTexture)
{
	STexture T;

	T.m_Name = _Name;
	T.m_pTexture = _pTexture;

	m_Textures.InsertLast(T);

	return true;
}

// ----------------------------------------------------------------
// Name:		RegisterTexture
// Description: None
// ----------------------------------------------------------------
bool CResourceServer::RegisterTexture(const CString &_Name, CAnimatedTexture *_pTexture)
{
	SAnimTexture T;

	T.m_Name = _Name;
	T.m_pTexture = _pTexture;

	m_AnimatedTextures.InsertLast(T);

	return true;
}

// ----------------------------------------------------------------
// Name:		ReleaseTexture
// Description: None
// ----------------------------------------------------------------
bool CResourceServer::ReleaseTexture(const CString &_Name)
{
	for (int i = 0; i < m_Textures.Length(); i++)
		if (_Name == m_Textures[i].m_Name)
		{
			SafeDelete(m_Textures[i].m_pTexture);
			m_Textures.EraseByIndex(i);
			return true;
		}

	return false;
}

// ----------------------------------------------------------------
// Name:		ReleaseAllTextures
// Description: None
// ----------------------------------------------------------------
void CResourceServer::ReleaseAllTextures()
{
	for (int i = 0; i < m_Textures.Length(); i++)
		SafeDelete(m_Textures[i].m_pTexture);

	for (int i = 0; i < m_AnimatedTextures.Length(); i++)
		SafeDelete(m_AnimatedTextures[i].m_pTexture);

	m_Textures.Clear();
	m_AnimatedTextures.Clear();
}

// ----------------------------------------------------------------
// Name:		DumpTextures
// Description: None
// ----------------------------------------------------------------
void CResourceServer::DumpTextures()
{
	CLog::Write("Texture Dump:\n");

	for (int i = 0; i < m_Textures.Length(); i++)
	{
		CLog::Write("  Index: %i\tName: %s\n", i, m_Textures[i].m_Name.CStr());
	}
}

// ----------------------------------------------------------------
// Name:		Animate
// Description: None
// ----------------------------------------------------------------
void CResourceServer::Animate(fp32 _ElapsedTime)
{
	for (int i = 0; i < m_AnimatedTextures.Length(); i++)
		m_AnimatedTextures[i].m_pTexture->Animate(_ElapsedTime);
}

// ----------------------------------------------------------------
// Name:		Animate
// Description: None
// ----------------------------------------------------------------
CMemorySample* CResourceServer::CreateSound(const CString &_Name, NFoo::CInputStream &_rStream, bool _Looped)
{
	for (int i = 0; i < m_Sounds.Length(); i++)
		if (_Name == m_Sounds[i].m_Name)
			return m_Sounds[i].m_pSound;

	SSound Sound;
	Sound.m_Name = _Name;
	Sound.m_pSound = new CMemorySample;
	Sound.m_pSound->LoadOGG(_Name.CStr()); // FIXME!!!!!!!

	m_Sounds.InsertLast(Sound);

	return Sound.m_pSound;
}

// ----------------------------------------------------------------
// Name:		ReleaseAllSounds
// Description: None
// ----------------------------------------------------------------
void CResourceServer::ReleaseAllSounds()
{
	for (int i = 0; i < m_Sounds.Length(); i++)
		SafeDelete(m_Sounds[i].m_pSound);

	m_Sounds.Clear();
}
