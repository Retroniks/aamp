// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// File: texture.h
//
// Copyright (C) Markus Buretorp
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

#ifndef FRAMEWORK_TEXTURE
#define FRAMEWORK_TEXTURE

#include <framework/base/array.h>
#include <framework/base/resource.h>
#include <framework/base/smartptr.h>
#include <framework/graphics/renderdevice.h>

namespace NFramework
{
	class CImage;
	class CInputStream;

	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	// Class:		CResource
	// Description: N/A
	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	class CTexture : public CResource
	{
		friend class CRenderDevice;

		typedef ERenderDeviceFmtColor EFmtColor;
		typedef ERenderDeviceTexClamp ETexClamp;
		typedef ERenderDeviceTexFilter ETexFilter;

		F_RTC_DECLARE(CTexture, CResource);
		F_RESOURCE_DECLARE(CTexture, "textures/");

	public:
		CTexture();
		~CTexture();

		void			SetTarget(ERenderDeviceTexture);
		void			Create();
		bool			Create(int Width, int Height, EFmtColor Format);
		bool			Create(CInputStream &, bool bGenMipmaps = false);
		bool			Create(const CImage &Image, bool bGenMipmaps = false);
		bool			Create(const class CString &Filename, bool bGenMipmaps = false);
		void			Destroy();

		void			SetClamp(ETexClamp Clamp);
		void			SetFilter(ETexFilter Minification);

		bool			SendImage2D(uint Target, const CImage &Image, bool bGenMipmaps = false);
		bool			SendImage2D(uint Target, const void *pData, int Width, int Height, EFmtColor Format, bool bGenMipmaps = false);
		bool			SendImage3D(uint Target, const void *pData, int Width, int Height, int Depth, EFmtColor Format);

		void			Bind(int Unit)		const;

		int				GetWidth()			const	{ return m_Width; }
		int				GetHeight()			const	{ return m_Height; }
		ivec2			GetSize()			const	{ return ivec2(m_Width, m_Height); }
		bool			IsOk()				const	{ return m_hTexture > 0; }

	private:
		uint			ChooseFormat(int InternalFormat);	
		uint			ChooseType(int InternalFormat);	
		EFmtColor		ChooseInternalFormat(const CImage &);

	private:
		uint16			m_Width;
		uint16			m_Height;

		uint			m_Target;
		uint			m_hTexture;
	};

	typedef TWeakPtr<CTexture> CTextureWP;
	typedef TSharedPtr<CTexture> CTextureSP;
}

#endif
