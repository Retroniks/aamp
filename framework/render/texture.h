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
#include <framework/render/renderdevice.h>

namespace NFramework
{
	class CImage;
	class CInputStream;

	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	// Class:		CTexture
	// Description: N/A
	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	class CTexture : public CResource
	{
		friend class CRenderTarget;
		friend class CRenderDevice;

		typedef ERenderDeviceFmtColor EFmtColor;
		typedef ERenderDeviceTexClamp ETexClamp;
		typedef ERenderDeviceTexFilter ETexFilter;

		F_CLASS_DECLARE(CTexture, CResource);
		F_RESOURCE_DECLARE(CTexture, "textures/");

	public:
		CTexture();
		~CTexture();

		// Creates a texture from a filename
		bool Create(const CString &Filename, ETexFilter Filter, ETexClamp Clamp);
		// Creates a texture from an image
		bool Create(const CImage &Image, ETexFilter Filter, ETexClamp Clamp);
		// Creates a texture from raw data
		bool Create(int Width, int Height, const void *pData, EFmtColor Format, ETexFilter Filter, ETexClamp Clamp);
		// Destroys the texture
		void Destroy();

		// Returns true if the texture is valid
		bool IsValid() const { return m_glTexture != 0; }
		// Returns the width of the texture
		int GetWidth()	const { return m_Width; }
		// Returns the height of the texture
		int	GetHeight()	const { return m_Height; }
		// Returns the dimensions of the texture
		ivec2 GetSize()	const { return ivec2(m_Width, m_Height); }

	private:
		void SetClamp(ETexClamp Clamp);
		void SetFilter(ETexFilter Minification);

		uint ChooseFormat(int InternalFormat);	
		uint ChooseType(int InternalFormat);	
		EFmtColor ChooseInternalFormat(const CImage &);

	private:
		uint m_glTarget;
		uint m_glTexture;
		uint16 m_Width;
		uint16 m_Height;
		bool m_bOwner : 1;
	};

	typedef TWeakPtr<CTexture> CTextureWP;
	typedef TSharedPtr<CTexture> CTextureSP;
}

#endif
