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
		friend class CRenderDevice;

		typedef ERenderDeviceFmtColor EFmtColor;
		typedef ERenderDeviceFmtDepth EFmtDepth;
		typedef ERenderDeviceTexClamp ETexClamp;
		typedef ERenderDeviceTexFilter ETexFilter;

		enum
		{
			MAX_COLOR_TEXTURES					= 4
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

		// Inlined functions
		bool		IsReady()					const	{ return m_bReady; }
		bool		HasColorTexture()			const	{ return m_hColorTextures[0] != 0; }
		bool		HasDepthTexture()			const	{ return m_hDepthTexture != 0; }
		bool		HasDepthBuffer()			const	{ return m_hDepthBuffer != 0; }
		int			GetWidth()					const	{ return m_Width; }
		int			GetHeight()					const	{ return m_Height; }
		int			GetNumColorTextures()		const	{ return m_nColorTextures; }
		uint		GetHandle()					const	{ return m_hRenderTarget; }
		int			GetMemoryUsage()			const	{ return m_MemoryUsage; }
		static int	GetTotalMemoryUsage();

		// !!! REMOVE !!!
		void BindColorTexture(int iUnit, int iTexture = 0) const;
		void BindDepthTexture(int iUnit) const;

	private:
		void		Reset();
		bool		CheckStatus();
		int			GetBytesPerPixel(EFmtColor);
		int			GetBytesPerPixel(EFmtDepth);

	private:
		bool		m_bReady;

		int			m_Width;
		int			m_Height;
		int			m_nColorTextures;

		uint		m_hRenderTarget;
		uint		m_hColorTextures[MAX_COLOR_TEXTURES];
		uint		m_hDepthTexture;
		uint		m_hDepthBuffer;
		uint		m_hStencilBuffer;
		EFmtDepth	m_FmtDepth;

		int			m_MemoryUsage;
		static int	ms_TotalMemoryUsage;
	};
}

#endif
