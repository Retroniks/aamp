// ----------------------------------------------------------------
// File: texture.h
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#ifndef FRAMEWORK_TEXTURE
#define FRAMEWORK_TEXTURE

#include <foo/base/base.h>
#include <framework/func/nocopy.h>
#include <framework/func/vector.h>

namespace NFoo { class CImage; class CInputStream; }

namespace NFramework
{
	//
	// Abstract Texture
	//
	class ITexture : CNonCopyable
	{
	public:
		virtual ~ITexture() { }
		virtual void Bind() const pure;
		virtual void BindToUnit(int Unit) const pure;
	};

	//
	// ???
	//
	class IAnimatedTexture : public ITexture
	{
	public:
		virtual void Animate(fp32) pure;
	};

	//
	// Static Texture
	//
	class CTexture : public ITexture
	{
	public:
		enum
		{
			// Filter
			FILTER_NEAREST,
			FILTER_NEAREST_MIPMAP,
			FILTER_LINEAR,
			FILTER_LINEAR_MIPMAP,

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

			// Integer Formats
			FORMAT_LUMINANCE8					= 0x8040,						// GL_LUMINANCE8
			FORMAT_RGB8							= 0x8051,						// GL_RGB8
			FORMAT_RGBA8						= 0x8058,						// GL_RGBA8

			// Float Formats
			FORMAT_LUMINANCE16F					= 0x881E,						// GL_LUMINANCE16F_ARB
			FORMAT_LUMINANCE32F					= 0x8818,						// GL_LUMINANCE32F_ARB
			FORMAT_RGB16F						= 0x881B,						// GL_RGB16F_ARB
			FORMAT_RGB32F						= 0x8815,						// GL_RGB32F_ARB
			FORMAT_RGBA16F						= 0x881A,						// GL_RGBA16F_ARB
			FORMAT_RGBA32F						= 0x8814						// GL_RGBA32F_ARB
		};

		CTexture();
		~CTexture();

		void			SetTarget(uintr);
		void			Create();
		bool			Create(int Width, int Height, int Format);
		bool			Create(NFoo::CInputStream &,			bool GenMipmaps = false);
		bool			Create(const NFoo::CImage &Image,		bool GenMipmaps = false);
		bool			Create(const class CString &Filename,	bool GenMipmaps = false);
		void			Release();

		void			SetWrap(int);
		void			SetFilter(int Min, int Mag);

		bool			SendImage2D(uintr Target, const NFoo::CImage  &Image, bool GenMipmaps = false);
		bool			SendImage2D(uintr Target, const uint8 *pData, int Width, int Height, int Format, bool GenMipmaps = false);
		bool			SendImage3D(uintr Target, const uint8 *pData, int Width, int Height, int Depth, int Format);

		void			CopyTo(int,int,int,int);

		void			Bind()			const;
		void			BindToUnit(int)	const;
		intr			GetWidth()		const	{ return m_Width;			}
		intr			GetHeight()		const	{ return m_Height;			}

	private:
		uintr			ChooseInternalFormat(const NFoo::CImage &);
		uintr			ChooseFormat(int InternalFormat);	
		uintr			ChooseType(int InternalFormat);	
		int				GetBytesPerPixelFromFormat(int InternalFormat);

		uint16			m_Width;
		uint16			m_Height;

		uintr			m_Target;
		uintr			m_hTexture;
	};

	//
	// Animated Texture
	//
	class CAnimatedTexture : public IAnimatedTexture
	{
	public:
		CAnimatedTexture();

		void			AddFrame(const ITexture *);
		void			Animate(fp32 ElapsedTime);
		void			Bind() const;
		void			BindToUnit(int) const;

		void			SetFramerate(fp32);

	private:
		fp32			m_Framerate;
		int				m_CurrentFrame;
		TVector<const ITexture*> m_Frames;
	};
}

#endif
