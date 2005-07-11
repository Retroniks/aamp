// ----------------------------------------------------------------
// File: texture.h
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#ifndef _FRAMEWORK_TEXTURE_
#define _FRAMEWORK_TEXTURE_

#include <foo/base/base.h>
#include <foo/func/stream.h>
#include <framework/base/base.h>
#include <framework/func/nocopy.h>
#include <framework/opengl/device.h>

namespace NFoo
{
	class CImage;
}

namespace NFramework
{
	//
	class ITexture : CNonCopyable
	{
	public:
		virtual ~ITexture() { }
		virtual void 	Bind() const pure;
		virtual void	Bind(int _Unit) const pure;
//		virtual ivec3	Size() const pure;
	};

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
			EFilter_Nearest,
			EFilter_NearestMipMap,
			EFilter_Linear,
			EFilter_LinearMipMap,

			EWrap_Repeat,
			EWrap_Clamp,
			EWrap_ClampToEdge,

			// Integer Formats
			EFormat_Luminance8					= ELuminance8,
			EFormat_RGB8						= ERGB8,
			EFormat_RGBA8						= ERGBA8,

			// Float Formats
			EFormat_Luminance16f				= ELuminance16f,
			EFormat_Luminance32f				= ELuminance32f,
			EFormat_RGB16f						= ERGB16f,
			EFormat_RGB32f						= ERGB32f,
			EFormat_RGBA16f						= ERGBA16f,
			EFormat_RGBA32f						= ERGBA32f,

			EFormat_Compress_RGB_DXT1			= ECompressedRGB_DXT1,
			EFormat_Compress_RGBA_DXT3			= ECompressedRGBA_DXT3,
			EFormat_Compress_RGBA_DXT5			= ECompressedRGBA_DXT5
//			EFormat_IsCompressed_RGB_DXT1,
//			EFormat_IsCompressed_RGBA_DXT3,
//			EFormat_IsCompressed_RGBA_DXT5
		};

		CTexture();
		~CTexture();

		void			SetTarget(uintr);
		void			Create();
		bool			Create(int _Width, int _Height, int _Format);
		bool			Create(NFoo::CInputStream &,			bool _GenMipmaps = false);
		bool			Create(const NFoo::CImage &_Image,		bool _GenMipmaps = false);
		bool			Create(const class CString &_Filename,	bool _GenMipmaps = false);
		void			Release();

		void			BeginRenderTo();
		void			EndRenderTo();
		void			CopyTo(int,int,int,int);

		void			SetWrap(int);
		void			SetMinFilter(int);
		void			SetMagFilter(int);

		bool			SendImage2D(uintr _Face,const NFoo::CImage &_Image, bool _GenMipmaps = false);
		bool			SendImage2D(uintr _Face,const uint8 *_pData,int _Width,int _Height,int _Format, bool _GenMipmaps = false);
		bool			SendImage3D(uintr _Face,const uint8 *_pData,int _Width,int _Height,int _Depth,int _Format);

		void			Bind()			const;
		void			Bind(int)		const;
//		ivec3			Size()			const	{ return ivec3(m_Width, m_Height, 0); }
		intr			Width()			const	{ return m_Width;			}
		intr			Height()		const	{ return m_Height;			}

	private:
		uintr			ChooseInternalFormat(const NFoo::CImage &);
		uintr			ChooseFormat(int _InternalFormat);	
		uintr			ChooseType(int _InternalFormat);	
		int				GetBytesPerPixelFromFormat(int _InternalFormat);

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
		void			Animate(fp32 _ElapsedTime);
		void			Bind() const;
		void			Bind(int) const;

		void			SetFramerate(fp32);
//		ivec3			Size() const { return ivec3(); }

	private:
		fp32			m_Framerate;
		int				m_CurrentFrame;
		TVector<const ITexture*> m_Frames;
	};
}

#endif
