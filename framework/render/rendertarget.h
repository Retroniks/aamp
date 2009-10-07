// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// File: rendertarget.h
//
// Copyright (C) Markus Buretorp
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

#ifndef FRAMEWORK_RENDERTARGET
#define FRAMEWORK_RENDERTARGET

#include "renderdevice.h"
#include "texture.h"

namespace NFramework
{
	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	// Class:		CRenderTarget
	// Description: N/A
	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	class CRenderTarget
	{
		F_CLASS_COPYPROTECT(CRenderTarget);

		friend class CRenderDevice;

		typedef ERenderDeviceFmtColor EFmtColor;
		typedef ERenderDeviceFmtDepth EFmtDepth;
		typedef ERenderDeviceTexClamp ETexClamp;
		typedef ERenderDeviceTexFilter ETexFilter;

		enum
		{
			MAX_COLOR_TEXTURES = 4
		};

	public:
		CRenderTarget();
		~CRenderTarget();

		// Creates an empty rendertarget
		bool Create(int Width, int Height);
		// Adds a color target
		bool AddColorTexture(EFmtColor Fmt, ETexFilter Filter, ETexClamp Clamp);
		// Adds a depth target
		bool AddDepthTexture(EFmtDepth Fmt, ETexFilter Filter, ETexClamp Clamp, bool bShadowMap);
		// Adds a depth target
		bool AddDepthBuffer(EFmtDepth Fmt);
		// Share depth target with another render target
		bool AddSharedDepthBuffer(CRenderTarget &);
		// Adds a stencil target
		bool AddStencilBuffer();
		// Generates mipmaps for all color targets
		void GenerateMipmaps();
		// Destroys the render target
		bool Destroy();

		// Returns a color texture 
		CTexture* GetColorTexture(int iIndex);
		// Returns the depth texture 
		CTexture* GetDepthTexture();

		// Inline functions
		bool		IsReady()					const	{ return m_bReady; }
		bool		HasColorTexture()			const	{ return m_glColorTextures[0] != 0; }
		bool		HasDepthTexture()			const	{ return m_glDepthTexture != 0; }
		bool		HasDepthBuffer()			const	{ return m_glDepthBuffer != 0; }
		int			GetWidth()					const	{ return m_Width; }
		int			GetHeight()					const	{ return m_Height; }
		int			GetNumColorTextures()		const	{ return m_nColorTextures; }
		int			GetMemoryUsage()			const	{ return m_MemoryUsage; }
		static int	GetTotalMemoryUsage();

	private:
		void		Reset();
		bool		CheckStatus();
		int			GetBytesPerPixel(EFmtColor);
		int			GetBytesPerPixel(EFmtDepth);

	private:
		bool		m_bReady;
		bool		m_bHasDepth;

		uint		m_glRenderTarget;
		uint		m_glColorTextures[MAX_COLOR_TEXTURES];
		uint		m_glDepthTexture;
		uint		m_glDepthBuffer;
		uint		m_glStencilBuffer;

		int16		m_Width;
		int16		m_Height;
		int16		m_nColorTextures;
		int16		m_DepthFmt;

		CTexture	m_ColorTextures[MAX_COLOR_TEXTURES];
		CTexture	m_DepthTexture;

		int32		m_MemoryUsage;
		static int	ms_TotalMemoryUsage;
	};
}

#endif
