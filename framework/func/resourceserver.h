// ----------------------------------------------------------------
// File: resourceserver.h
//
// (C) Markus Buretorp
// ----------------------------------------------------------------

#ifndef _FRAMEWORK_RESOURCESERVER_
#define _FRAMEWORK_RESOURCESERVER_

#include <framework/func/string.h>
#include <framework/func/instance.h>

namespace NFoo
{
	class CImage;
	class CInputStream;
}

namespace NFramework
{
	class ITexture;
	class CTexture;
	class CAnimatedTexture;
	class CMemorySample;

	//
	// Resource Server
	//
	class CResourceServer : public TInstancePtr<CResourceServer>
	{
		struct STexture
		{
			CString				m_Name;
			CTexture*			m_pTexture;
		};

		struct SAnimTexture
		{
			CString				m_Name;
			CAnimatedTexture*	m_pTexture;
		};

		struct SSound
		{
			CString				m_Name;
			CMemorySample*		m_pSound;
		};

	public:
		CResourceServer();
		~CResourceServer();

		void					Animate(fp32 _ElapsedTime);

		// Texture
		CTexture*				Create2DTexture(const CString &_Name, const NFoo::CImage &, bool GenMipmaps = false);
		CTexture*				Create2DTexture(const CString &_Name, const CString &_Filename, bool GenMipmaps = false);
		CTexture*				Create2DTexture(const CString &_Name, NFoo::CInputStream &, bool GenMipmaps = false);
		CTexture*				CreateCubeTexture(const CString &_Name, const NFoo::CImage *, bool GenMipmaps = false);
		CTexture*				CreateCubeTexture(const CString &_Name, const CString _aFilenames[6], bool GenMipmaps = false);
		CAnimatedTexture*		CreateAnimTexture(const CString &_Name, const TVector<CString> _Filenames, bool GenMipmaps = false);
		bool					RegisterTexture(const CString &_Name, CTexture *);
		bool					RegisterTexture(const CString &_Name, CAnimatedTexture *);
		bool					ReleaseTexture(const CString &_Name);
		bool					ReleaseTexture(const CTexture *);

		void					ReleaseAllTextures();
		void					ReloadAllTextues();
		void					DumpTextures();

//		void					SetMaxTextureSize(int _Size) { m_MaxTextureSize = _Size; }
//		int32					TextureCount() const { return m_Textures.Length(); }

		// Sound
		CMemorySample*			CreateSound(const CString &_Name, NFoo::CInputStream &, bool _Looped);
		void					ReleaseAllSounds();

	private:
		bool					NeedPostProcessing(const NFoo::CImage &_Image) const;
		NFoo::CImage			DoPostProcessing(const NFoo::CImage &_Image);

		int16					m_MaxTextureSize;
		TVector<STexture>		m_Textures;
		TVector<SAnimTexture>	m_AnimatedTextures;
		TVector<SSound>			m_Sounds;
	};

}

#endif
