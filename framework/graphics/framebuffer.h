// ----------------------------------------------------------------
// File: framebuffer.h
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#ifndef FRAMEWORK_FRAMEBUFFER
#define FRAMEWORK_FRAMEBUFFER

#include <framework/base/base.h>

namespace NFramework
{
	class CFramebuffer
	{
		enum
		{
			MAX_COLOR_TEXTURES					= 4
		};

	public:
		enum EColorFormat
		{
			// Color Integer Formats
			FORMAT_LUMINANCE8					= 0x8040,						// GL_LUMINANCE8
			FORMAT_RGB8							= 0x8051,						// GL_RGB8
			FORMAT_RGBA8						= 0x8058,						// GL_RGBA8

			// Color Float Formats
			FORMAT_LUMINANCE16F					= 0x881E,						// GL_LUMINANCE16F_ARB
			FORMAT_LUMINANCE32F					= 0x8818,						// GL_LUMINANCE32F_ARB
			FORMAT_RGB16F						= 0x881B,						// GL_RGB16F_ARB
			FORMAT_RGB32F						= 0x8815,						// GL_RGB32F_ARB
			FORMAT_RGBA16F						= 0x881A,						// GL_RGBA16F_ARB
			FORMAT_RGBA32F						= 0x8814						// GL_RGBA32F_ARB
		};

		enum EDepthFormat
		{
			FORMAT_UNDEFINED					= 0,
			FORMAT_DEPTH16						= 0x81A5,						// GL_DEPTH_COMPONENT16
			FORMAT_DEPTH24						= 0x81A6,						// GL_DEPTH_COMPONENT24
			FORMAT_DEPTH32						= 0x81A7,						// GL_DEPTH_COMPONENT32
			FORMAT_DEPTH24_STENCIL8				= 0x88F0						// GL_DEPTH24_STENCIL8_EXT
		};

		enum ETarget
		{
			// Texture Targets
			TARGET_TEXTURE_2D					= 0x0DE1,						// GL_TEXTURE_2D
			TARGET_TEXTURE_RECT					= 0x84F5,						// GL_TEXTURE_RECTANGLE_ARB
			TARGET_TEXTURE_CUBE_MAP				= 0x8513						// GL_TEXTURE_CUBE_MAP
		};

		enum EFilter
		{
			// Filter
			FILTER_NEAREST						= 0x2600,
			FILTER_NEAREST_MIPMAP				= 0x2700,
			FILTER_LINEAR						= 0x2601,
			FILTER_LINEAR_MIPMAP				= 0x2703
		};

		enum EWrapMode
		{
			// Wrap
			WRAP_REPEAT							= 0x2901,						// GL_REPEAT
			WRAP_CLAMP							= 0x2900,						// GL_CLAMP
			WRAP_CLAMP_TO_EDGE					= 0x812F						// GL_CLAMP_TO_EDGE
		};

		enum EFace
		{
			FACE_CUBE_MAP_POS_X					= 0x8515,						// GL_TEXTURE_CUBE_MAP_POSITIVE_X
			FACE_CUBE_MAP_NEG_X					= 0x8516,						// GL_TEXTURE_CUBE_MAP_NEGATIVE_X
			FACE_CUBE_MAP_POS_Y					= 0x8517,						// GL_TEXTURE_CUBE_MAP_POSITIVE_Y
			FACE_CUBE_MAP_NEG_Y					= 0x8518,						// GL_TEXTURE_CUBE_MAP_NEGATIVE_Y
			FACE_CUBE_MAP_POS_Z					= 0x8519,						// GL_TEXTURE_CUBE_MAP_POSITIVE_Z
			FACE_CUBE_MAP_NEG_Z					= 0x851A						// GL_TEXTURE_CUBE_MAP_NEGATIVE_Z
		};

		CFramebuffer();
		~CFramebuffer();

		bool			Create(int Width, int Height);
		bool			AddColorTexture(EColorFormat Format, EFilter MinFilter, EFilter MagFilter, EWrapMode Wrap);
		bool			AddDepthTexture(EDepthFormat Format, EFilter MinFilter, EFilter MagFilter, EWrapMode Wrap, bool IsShadowMap);
		bool			AddDepthBuffer(EDepthFormat Format);
		void			ShareDepthBuffer(CFramebuffer &);
		void			GenerateMipmaps();
		bool			Destroy();

		void			BindColorTexture(int Unit, int i = 0);
		void			BindDepthTexture(int Unit);

		bool			IsReady()				const	{ return m_Ready; }
		bool			HasColorTexture()		const	{ return m_hColorTextures[0] != 0; }
		bool			HasDepthTexture()		const	{ return m_hDepthTexture != 0; }
		bool			HasDepthBuffer()		const	{ return m_hDepthBuffer != 0; }
		int				GetWidth()				const	{ return m_Width; }
		int				GetHeight()				const	{ return m_Height; }
		int				GetNumColorTextures()	const	{ return m_NumColorTextures; }
		uint			GetHandle()				const	{ return m_hFrameBuffer; }
		EDepthFormat	GetDepthFormat()		const	{ return m_DepthFormat; }
		int				GetMemoryUsage()		const	{ return m_MemoryUsage; }
		static int		GetTotalMemoryUsage();

	private:
		bool			CheckStatus();
		int				GetBytesPerPixel(EColorFormat);
		int				GetBytesPerPixel(EDepthFormat);

	private:
		bool			m_Ready;

		int				m_Width;
		int				m_Height;
		int				m_NumColorTextures;

		uint			m_hFrameBuffer;
		uint			m_hColorTextures[MAX_COLOR_TEXTURES];
		uint			m_hDepthTexture;
		uint			m_hDepthBuffer;
		EDepthFormat	m_DepthFormat;

		int				m_MemoryUsage;
		static int		ms_TotalMemoryUsage;
	};
}

#endif
