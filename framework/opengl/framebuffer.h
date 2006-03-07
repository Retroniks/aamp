// ----------------------------------------------------------------
// File: framebuffer.h
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#ifndef FRAMEWORK_FRAMEBUFFER
#define FRAMEWORK_FRAMEBUFFER

#include <foo/base/base.h>

namespace NFramework
{
	class CFramebuffer
	{
	public:
		CFramebuffer();
		~CFramebuffer();

		bool		Create(int Width, int Height);
		bool		Destroy();

		void		Bind();
		void		BindTexture();
		void		Release();

		bool		IsReady()			const	{ return m_Ready; }
		int16		GetWidth()			const	{ return m_Width; }
		int16		GetHeight()			const	{ return m_Height; }

	private:
		bool		CheckStatus();

		bool		m_Ready;

		int16		m_Width;
		int16		m_Height;

		uintr		m_hFrameBuffer;
		uintr		m_hColorBuffer;
		uintr		m_hDepthBuffer;
		uintr		m_hStencilBuffer;
	};
}

#endif
