// ----------------------------------------------------------------
// File: texture.h
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#ifndef FRAMEWORK_TEXTURE
#define FRAMEWORK_TEXTURE

#include <framework/base/array.h>
#include <framework/base/resource.h>
#include <framework/base/shared_ptr.h>
#include <framework/graphics/graphicsdevice.h>

namespace NFramework
{
	class CImage;
	class CTexture;
	class CInputStream;

	typedef TWeakPtr<CTexture> CTextureWPtr;
	typedef TSharedPtr<CTexture> CTextureSPtr;

	//
	// Texture Interface
	//
	class CTextureBase : public CResource
	{
		FW_RTC_DECLARE(CTextureBase, CResource);

	public:
		virtual ~CTextureBase() { }
		virtual void Bind(int Unit) const pure;
	};

	//
	// Animated Texture Interface
	//
	class CAnimatedTextureBase : public CTextureBase
	{
	public:
		virtual void Animate(fp32) pure;
	};

	//
	// Static Texture
	//
	class CTexture : public CTextureBase
	{
		typedef NGraphicsKit::ETextureFilter ETextureFilter;
		typedef NGraphicsKit::EColorFormat EColorFormat;

		FW_RTC_DECLARE(CTexture, CTextureBase);
		FW_RESOURCE_DECLARE(CTexture, "textures/");

	public:
		enum
		{
			// Wrap
			WRAP_REPEAT,
			WRAP_CLAMP,
			WRAP_CLAMP_TO_EDGE,

			// Texture Targets
			TARGET_TEXTURE_1D					= 0x0DE0,						// GL_TEXTURE_1D
			TARGET_TEXTURE_2D					= 0x0DE1,						// GL_TEXTURE_2D
			TARGET_TEXTURE_3D					= 0x806F,						// GL_TEXTURE_3D
			TARGET_TEXTURE_RECT					= 0x84F5,						// GL_TEXTURE_RECTANGLE_ARB
			TARGET_TEXTURE_CUBE_MAP				= 0x8513,						// GL_TEXTURE_CUBE_MAP

			FACE_CUBE_MAP_POS_X					= 0x8515,						// GL_TEXTURE_CUBE_MAP_POSITIVE_X
			FACE_CUBE_MAP_NEG_X					= 0x8516,						// GL_TEXTURE_CUBE_MAP_NEGATIVE_X
			FACE_CUBE_MAP_POS_Y					= 0x8517,						// GL_TEXTURE_CUBE_MAP_POSITIVE_Y
			FACE_CUBE_MAP_NEG_Y					= 0x8518,						// GL_TEXTURE_CUBE_MAP_NEGATIVE_Y
			FACE_CUBE_MAP_POS_Z					= 0x8519,						// GL_TEXTURE_CUBE_MAP_POSITIVE_Z
			FACE_CUBE_MAP_NEG_Z					= 0x851A,						// GL_TEXTURE_CUBE_MAP_NEGATIVE_Z
		};

		CTexture();
		~CTexture();

		void			SetTarget(uint);
		void			Create();
		bool			Create(int Width, int Height, EColorFormat Format);
		bool			Create(CInputStream &, bool bGenMipmaps = false);
		bool			Create(const CImage &Image, bool bGenMipmaps = false);
		bool			Create(const class CString &Filename, bool bGenMipmaps = false);
		void			Destroy();

		void			SetWrap(int);
		void			SetFilter(ETextureFilter Minification, ETextureFilter Magnification);

		bool			SendImage2D(uint Target, const CImage &Image, bool bGenMipmaps = false);
		bool			SendImage2D(uint Target, const void *pData, int Width, int Height, EColorFormat Format, bool bGenMipmaps = false);
		bool			SendImage3D(uint Target, const void *pData, int Width, int Height, int Depth, EColorFormat Format);

		void			Bind(int Unit)		const;

		int				GetWidth()			const	{ return m_Width; }
		int				GetHeight()			const	{ return m_Height; }
		ivec2			GetSize()			const	{ return ivec2(m_Width, m_Height); }
		bool			IsOk()				const	{ return m_hTexture > 0; }

	private:
		uint			ChooseFormat(int InternalFormat);	
		uint			ChooseType(int InternalFormat);	
		int				GetBytesPerPixelFromFormat(int InternalFormat);
		EColorFormat	ChooseInternalFormat(const CImage &);

	private:
		uint16			m_Width;
		uint16			m_Height;

		uint			m_Target;
		uint			m_hTexture;
	};

	//
	// Animated Texture
	//
	class CAnimatedTexture : public CAnimatedTextureBase
	{
	public:
		CAnimatedTexture();

		void			AddFrame(const CTextureBase *);
		void			Animate(fp32 ElapsedTime);
		void			Bind(int Unit) const;

		void			SetFramerate(fp32);

	private:
		fp32			m_Framerate;
		int				m_CurrentFrame;
		TArray<const CTextureBase*> m_Frames;
	};
}

#endif
