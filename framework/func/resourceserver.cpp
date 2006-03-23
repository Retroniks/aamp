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
#include <framework/audio/sample/sample.h>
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
bool CResourceServer::NeedPostProcessing(const NFoo::CImage &Image) const
{
	return m_MaxTextureSize > 0 && (Image.Format().Width() > m_MaxTextureSize || Image.Format().Height() > m_MaxTextureSize);
}

// ----------------------------------------------------------------
// Name:		DoPostProcessing
// Description: None
// ----------------------------------------------------------------
NFoo::CImage CResourceServer::DoPostProcessing(const NFoo::CImage &Image)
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

	return Image;
}

// ----------------------------------------------------------------
// Name:		Create2DTexture
// Description: None
// ----------------------------------------------------------------
CTexture* CResourceServer::Create2DTexture(const CString &Name, const NFoo::CImage &Image, bool GenMipmaps)
{
	for (int i = 0; i < m_Textures.GetLength(); i++)
		if (Name == m_Textures[i].m_Name)
			return m_Textures[i].m_pTexture;

	STexture Texture;
	Texture.m_Name = Name;
	Texture.m_pTexture = new CTexture();

	if (NeedPostProcessing(Image))
		Texture.m_pTexture->Create(DoPostProcessing(Image), GenMipmaps);
	else
		Texture.m_pTexture->Create(Image, GenMipmaps);

	m_Textures.InsertLast(Texture);

	return Texture.m_pTexture;
}

// ----------------------------------------------------------------
// Name:		Create2DTexture
// Description: None
// ----------------------------------------------------------------
CTexture* CResourceServer::Create2DTexture(const CString &Name, NFoo::CInputStream &rStream, bool GenMipmaps)
{
	NFoo::CImage Image;

	if (!Image.Load(rStream))
		return false;

	return Create2DTexture(Name, Image, GenMipmaps);
}

// ----------------------------------------------------------------
// Name:		Create2DTexture
// Description: None
// ----------------------------------------------------------------
CTexture* CResourceServer::Create2DTexture(const CString &Name, const CString &Filename, bool GenMipmaps)
{
	NFoo::CFileReader File(Filename.GetPointer());

	return Create2DTexture(Name, File, GenMipmaps);
}

// ----------------------------------------------------------------
// Name:		CreateCubeTexture
// Description: None
// ----------------------------------------------------------------
CTexture* CResourceServer::CreateCubeTexture(const CString &Name, const CString aFilenames[6], bool GenMipmaps)
{
	NFoo::CImage Images[6];

	for (int i = 0; i < 6; i++)
	{
		NFoo::CFileReader File(aFilenames[i].GetPointer());

		if (!Images[i].Load(File))
			return 0x0;
	}

	return CreateCubeTexture(Name, Images, GenMipmaps);
}

// ----------------------------------------------------------------
// Name:		CreateCubeTexture
// Description: None
// ----------------------------------------------------------------
CTexture* CResourceServer::CreateCubeTexture(const CString &Name, const NFoo::CImage *pImages, bool GenMipmaps)
{
	for (int i = 0; i < m_Textures.GetLength(); i++)
		if (Name == m_Textures[i].m_Name)
			return m_Textures[i].m_pTexture;

	STexture Texture;
	Texture.m_Name = Name;
	Texture.m_pTexture = new CTexture;
	Texture.m_pTexture->SetTarget(ETextureCubeMap);
	Texture.m_pTexture->Create();

	for (int i = 0; i < 6; i++)
		Texture.m_pTexture->SendImage2D(ETextureCubeMapPosX + i, pImages[i], GenMipmaps);

	m_Textures.InsertLast(Texture);

	return Texture.m_pTexture;
}

// ----------------------------------------------------------------
// Name:		CreateAnimTexture
// Description: None
// ----------------------------------------------------------------
CAnimatedTexture* CResourceServer::CreateAnimTexture(const CString &Name, const TVector<CString> Filenames, bool GenMipmaps)
{
	for (int i = 0; i < m_AnimatedTextures.GetLength(); i++)
		if (Name == m_AnimatedTextures[i].m_Name)
			return m_AnimatedTextures[i].m_pTexture;

	SAnimTexture Texture;
	Texture.m_Name = Name;
	Texture.m_pTexture = new CAnimatedTexture;

	for (int i = 0; i < Filenames.GetLength(); i++)
	{
		CTexture *pTex = Create2DTexture(Filenames[i], Filenames[i], GenMipmaps);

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
bool CResourceServer::RegisterTexture(const CString &Name, CTexture *pTexture)
{
	STexture T;

	T.m_Name = Name;
	T.m_pTexture = pTexture;

	m_Textures.InsertLast(T);

	return true;
}

// ----------------------------------------------------------------
// Name:		RegisterTexture
// Description: None
// ----------------------------------------------------------------
bool CResourceServer::RegisterTexture(const CString &Name, CAnimatedTexture *pTexture)
{
	SAnimTexture T;

	T.m_Name = Name;
	T.m_pTexture = pTexture;

	m_AnimatedTextures.InsertLast(T);

	return true;
}

// ----------------------------------------------------------------
// Name:		ReleaseTexture
// Description: None
// ----------------------------------------------------------------
bool CResourceServer::ReleaseTexture(const CString &Name)
{
	for (int i = 0; i < m_Textures.GetLength(); i++)
		if (Name == m_Textures[i].m_Name)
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
	for (int i = 0; i < m_Textures.GetLength(); i++)
		SafeDelete(m_Textures[i].m_pTexture);

	for (int i = 0; i < m_AnimatedTextures.GetLength(); i++)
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

	for (int i = 0; i < m_Textures.GetLength(); i++)
	{
		CLog::Write("  Index: %i\tName: %s\n", i, m_Textures[i].m_Name.GetPointer());
	}
}

// ----------------------------------------------------------------
// Name:		Animate
// Description: None
// ----------------------------------------------------------------
void CResourceServer::Animate(fp32 ElapsedTime)
{
	for (int i = 0; i < m_AnimatedTextures.GetLength(); i++)
		m_AnimatedTextures[i].m_pTexture->Animate(ElapsedTime);
}

// ----------------------------------------------------------------
// Name:		LoadSample
// Description: None
// ----------------------------------------------------------------
CMemorySample* CResourceServer::LoadSample(const CString &Name, NFoo::CInputStream &rStream, bool Looped)
{
	if (!rStream.IsReady())
		return 0x0;

	for (int i = 0; i < m_Sounds.GetLength(); i++)
		if (Name == m_Sounds[i].m_Name)
			return m_Sounds[i].m_pSound;

	SSound Sound;
	Sound.m_Name = Name;
	Sound.m_pSound = new CMemorySample;
	Sound.m_pSound->LoadWAV(rStream);

	m_Sounds.InsertLast(Sound);

	return Sound.m_pSound;
}

// ----------------------------------------------------------------
// Name:		ReleaseAllSounds
// Description: None
// ----------------------------------------------------------------
void CResourceServer::ReleaseAllSounds()
{
	for (int i = 0; i < m_Sounds.GetLength(); i++)
		SafeDelete(m_Sounds[i].m_pSound);

	m_Sounds.Clear();
}
