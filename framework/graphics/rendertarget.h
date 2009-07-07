// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// File: rendertarget.h
//
// Copyright (C) Markus Buretorp
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

#ifndef FRAMEWORK_RENDERTARGET
#define FRAMEWORK_RENDERTARGET

#include <framework/graphics/renderdevice.h>

namespace NFramework
{
	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	// Class:		CRenderTarget
	// Description: N/A
	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	class CRenderTarget
	{
		typedef NGraphicsKit::EColorFormat EColorFormat;
		typedef NGraphicsKit::EDepthFormat EDepthFormat;
		typedef NGraphicsKit::ETextureFilter ETextureFilter;

		enum
		{
			MAX_COLOR_TEXTURES					= 4
		};

	public:
		enum ETarget
		{
			// Texture Targets
			TARGET_TEXTURE_2D					= 0x0DE1,						// GL_TEXTURE_2D
			TARGET_TEXTURE_RECT					= 0x84F5,						// GL_TEXTURE_RECTANGLE_ARB
			TARGET_TEXTURE_CUBE_MAP				= 0x8513						// GL_TEXTURE_CUBE_MAP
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

		CRenderTarget();
		~CRenderTarget();

		bool			Create(int Width, int Height);
		bool			AddColorTexture(EColorFormat Format, ETextureFilter MinFilter, ETextureFilter MagFilter, EWrapMode Wrap);
		bool			AddDepthTexture(EDepthFormat Format, ETextureFilter MinFilter, ETextureFilter MagFilter, EWrapMode Wrap, bool bShadowMap);
		bool			AddDepthBuffer(EDepthFormat Format);
		void			AddSharedDepthBuffer(CRenderTarget &);
		bool			AddStencilBuffer();
		void			GenerateMipmaps();
		bool			Destroy();

		void			BindColorTexture(int iUnit, int iTexture = 0) const;
		void			BindDepthTexture(int iUnit) const;

		bool			IsReady()					const	{ return m_bReady; }
		bool			HasColorTexture()			const	{ return m_hColorTextures[0] != 0; }
		bool			HasDepthTexture()			const	{ return m_hDepthTexture != 0; }
		bool			HasDepthBuffer()			const	{ return m_hDepthBuffer != 0; }
		int				GetWidth()					const	{ return m_Width; }
		int				GetHeight()					const	{ return m_Height; }
		int				GetNumColorTextures()		const	{ return m_NumColorTextures; }
		uint			GetHandle()					const	{ return m_hFrameBuffer; }
		int				GetMemoryUsage()			const	{ return m_MemoryUsage; }
		EDepthFormat	GetDepthFormat()			const	{ return m_DepthFormat; }
		static int		GetTotalMemoryUsage();

	private:
		void			Reset();
		bool			CheckStatus();
		int				GetBytesPerPixel(EColorFormat);
		int				GetBytesPerPixel(EDepthFormat);

	private:
		bool			m_bReady;

		int				m_Width;
		int				m_Height;
		int				m_NumColorTextures;

		uint			m_hFrameBuffer;
		uint			m_hColorTextures[MAX_COLOR_TEXTURES];
		uint			m_hDepthTexture;
		uint			m_hDepthBuffer;
		uint			m_hStencilBuffer;
		EDepthFormat	m_DepthFormat;

		int				m_MemoryUsage;
		static int		ms_TotalMemoryUsage;
	};
}

#endif
