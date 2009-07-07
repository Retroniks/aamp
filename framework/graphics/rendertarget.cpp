// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// File: rendertarget.cpp
//
// Copyright (C) Markus Buretorp
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

#include <sdk/glew/glew.h>

#include <framework/base/libc.h>
#include <framework/base/system.h>
#include "rendertarget.h"
#include "renderdevice.h"

using namespace NFramework;

int NFramework::CRenderTarget::ms_TotalMemoryUsage = 0;

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	CRenderTarget
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
CRenderTarget::CRenderTarget()
{
	Reset();
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	~CRenderTarget
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
CRenderTarget::~CRenderTarget()
{
	Destroy();
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	CheckStatus
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
bool CRenderTarget::CheckStatus()
{
	NGraphicsKit::CheckError();

	int Status = glCheckFramebufferStatusEXT(GL_FRAMEBUFFER_EXT);

	F_ASSERT(Status == GL_FRAMEBUFFER_COMPLETE_EXT);

	if (Status == GL_FRAMEBUFFER_COMPLETE_EXT)
		return true;
	else if (Status == GL_FRAMEBUFFER_UNSUPPORTED_EXT)
		return false;

	F_BREAKPOINT();
	return false;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	Create
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
bool CRenderTarget::Create(int Width, int Height)
{
	m_Width = Width;
	m_Height = Height;

	glGenFramebuffersEXT(1, &m_hFrameBuffer);

	m_bReady = true;

	return true;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	AddColorTexture
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
bool CRenderTarget::AddColorTexture(EColorFormat Format, ETextureFilter MinFilter, ETextureFilter MagFilter, EWrapMode Wrap)
{
	if (m_hFrameBuffer == 0 || m_NumColorTextures >= MAX_COLOR_TEXTURES)
		return false;

	int i = m_NumColorTextures++;

	glBindFramebufferEXT(GL_FRAMEBUFFER_EXT, m_hFrameBuffer);

	glGenTextures(1, &m_hColorTextures[i]);
	glBindTexture(GL_TEXTURE_2D, m_hColorTextures[i]);
	glTexImage2D(GL_TEXTURE_2D, 0, Format, m_Width, m_Height, 0, GL_RGBA, GL_UNSIGNED_BYTE, 0x0);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, Wrap);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, Wrap);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, MinFilter);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, MagFilter);

	if (MinFilter == NGraphicsKit::FILTER_NEAREST_MIPMAP ||  MinFilter == NGraphicsKit::FILTER_LINEAR_MIPMAP)
		glGenerateMipmapEXT(GL_TEXTURE_2D);

	glBindTexture(GL_TEXTURE_2D, 0);
	glFramebufferTexture2DEXT(GL_FRAMEBUFFER_EXT, GL_COLOR_ATTACHMENT0_EXT+i, GL_TEXTURE_2D, m_hColorTextures[i], 0);

	if (!CheckStatus())
		return false;

	glBindFramebufferEXT(GL_FRAMEBUFFER_EXT, 0);

	m_MemoryUsage += m_Width * m_Height * GetBytesPerPixel(Format);
	ms_TotalMemoryUsage += m_MemoryUsage;

	return true;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	AddDepthTexture
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
bool CRenderTarget::AddDepthTexture(EDepthFormat Format, ETextureFilter MinFilter, ETextureFilter MagFilter, EWrapMode Wrap, bool bShadowMap)
{
	if (m_hFrameBuffer == 0 || Format == NGraphicsKit::FORMAT_DEPTH_UNDEFINED)
		return false;

	glBindFramebufferEXT(GL_FRAMEBUFFER_EXT, m_hFrameBuffer);

	glGenTextures(1, &m_hDepthTexture);
	glBindTexture(GL_TEXTURE_2D, m_hDepthTexture);

	if (Format == NGraphicsKit::FORMAT_DEPTH24_STENCIL8)
		glTexImage2D(GL_TEXTURE_2D, 0, Format, m_Width, m_Height, 0, GL_DEPTH_STENCIL_EXT, GL_UNSIGNED_INT_24_8_EXT, 0x0);
	else
		glTexImage2D(GL_TEXTURE_2D, 0, Format, m_Width, m_Height, 0, GL_DEPTH_COMPONENT, GL_UNSIGNED_BYTE, 0x0);

	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, Wrap);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, Wrap);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, MinFilter);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, MagFilter);
	glTexParameteri(GL_TEXTURE_2D, GL_DEPTH_TEXTURE_MODE_ARB, GL_LUMINANCE);

	if (bShadowMap)
	{
		glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_COMPARE_MODE_ARB, GL_COMPARE_R_TO_TEXTURE_ARB);
		glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_COMPARE_FUNC, GL_LEQUAL);
	}

	glBindTexture(GL_TEXTURE_2D, 0);

	glFramebufferTexture2DEXT(GL_FRAMEBUFFER_EXT, GL_DEPTH_ATTACHMENT_EXT, GL_TEXTURE_2D, m_hDepthTexture, 0);
	if (Format == NGraphicsKit::FORMAT_DEPTH24_STENCIL8)
		glFramebufferTexture2DEXT(GL_FRAMEBUFFER_EXT, GL_STENCIL_ATTACHMENT_EXT, GL_TEXTURE_2D, m_hDepthTexture, 0);

	if (!HasColorTexture())
	{
		glDrawBuffer(GL_NONE);
		glReadBuffer(GL_NONE);
	}

	if (!CheckStatus())
		return false;

	glBindFramebufferEXT(GL_FRAMEBUFFER_EXT, 0);

	if (!HasColorTexture())
	{
		glDrawBuffer(GL_BACK);
		glReadBuffer(GL_BACK);
	}

	m_DepthFormat = Format;
	m_MemoryUsage += m_Width * m_Height * GetBytesPerPixel(Format);
	ms_TotalMemoryUsage += m_MemoryUsage;

	return true;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	AddDepthBuffer
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
bool CRenderTarget::AddDepthBuffer(EDepthFormat Format)
{
	if (m_hFrameBuffer == 0 || Format == NGraphicsKit::FORMAT_DEPTH_UNDEFINED)
		return false;

	glBindFramebufferEXT(GL_FRAMEBUFFER_EXT, m_hFrameBuffer);

	glGenRenderbuffersEXT(1, &m_hDepthBuffer);
	glBindRenderbufferEXT(GL_RENDERBUFFER_EXT, m_hDepthBuffer);
	glRenderbufferStorageEXT(GL_RENDERBUFFER_EXT, Format, m_Width, m_Height);

	glFramebufferRenderbufferEXT(GL_FRAMEBUFFER_EXT, GL_DEPTH_ATTACHMENT_EXT, GL_RENDERBUFFER_EXT, m_hDepthBuffer);
	if (Format == NGraphicsKit::FORMAT_DEPTH24_STENCIL8)
		glFramebufferRenderbufferEXT(GL_FRAMEBUFFER_EXT, GL_STENCIL_ATTACHMENT_EXT, GL_RENDERBUFFER_EXT, m_hDepthBuffer);

	if (!CheckStatus())
		return false;

	glBindFramebufferEXT(GL_FRAMEBUFFER_EXT, 0);

	m_DepthFormat = Format;
	m_MemoryUsage += m_Width * m_Height * GetBytesPerPixel(Format);
	ms_TotalMemoryUsage += m_MemoryUsage;

	return true;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	ShareDepthBuffer
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void NFramework::CRenderTarget::AddSharedDepthBuffer(CRenderTarget &f)
{
	if (m_hFrameBuffer == 0 || f.GetDepthFormat() == NGraphicsKit::FORMAT_DEPTH_UNDEFINED)
		return;

	glBindFramebufferEXT(GL_FRAMEBUFFER_EXT, m_hFrameBuffer);

	if (f.HasDepthBuffer())
	{
		m_DepthFormat = f.m_DepthFormat;
		m_hDepthBuffer = f.m_hDepthBuffer;

		glFramebufferRenderbufferEXT(GL_FRAMEBUFFER_EXT, GL_DEPTH_ATTACHMENT_EXT, GL_RENDERBUFFER_EXT, f.m_hDepthBuffer);
		if (f.GetDepthFormat() == NGraphicsKit::FORMAT_DEPTH24_STENCIL8)
			glFramebufferRenderbufferEXT(GL_FRAMEBUFFER_EXT, GL_STENCIL_ATTACHMENT_EXT, GL_RENDERBUFFER_EXT, f.m_hDepthBuffer);
	}
	else if (f.HasDepthTexture())
	{
		m_DepthFormat = f.m_DepthFormat;
		m_hDepthTexture = f.m_hDepthTexture;

		glFramebufferTexture2DEXT(GL_FRAMEBUFFER_EXT, GL_DEPTH_ATTACHMENT_EXT, GL_TEXTURE_2D, f.m_hDepthTexture, 0);
		if (f.GetDepthFormat() == NGraphicsKit::FORMAT_DEPTH24_STENCIL8)
			glFramebufferTexture2DEXT(GL_FRAMEBUFFER_EXT, GL_STENCIL_ATTACHMENT_EXT, GL_TEXTURE_2D, f.m_hDepthTexture, 0);
	}

	glBindFramebufferEXT(GL_FRAMEBUFFER_EXT, 0);
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	AddStencilBuffer
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
bool NFramework::CRenderTarget::AddStencilBuffer()
{
	if (m_hFrameBuffer == 0)
		return false;

	glBindFramebufferEXT(GL_FRAMEBUFFER_EXT, m_hFrameBuffer);

	glGenRenderbuffersEXT(1, &m_hStencilBuffer);
	glBindRenderbufferEXT(GL_RENDERBUFFER_EXT, m_hStencilBuffer);
	glRenderbufferStorageEXT(GL_RENDERBUFFER_EXT, GL_STENCIL_INDEX, m_Width, m_Height);

	glFramebufferRenderbufferEXT(GL_FRAMEBUFFER_EXT, GL_STENCIL_ATTACHMENT_EXT, GL_RENDERBUFFER_EXT, m_hStencilBuffer);

	if (!CheckStatus())
		return false;

	glBindFramebufferEXT(GL_FRAMEBUFFER_EXT, 0);

	m_MemoryUsage += m_Width * m_Height;
	ms_TotalMemoryUsage += m_MemoryUsage;

	return true;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	GenerateMipmaps
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void NFramework::CRenderTarget::GenerateMipmaps()
{
	for (int i = 0; i < m_NumColorTextures; i++)
	{
		glBindTexture(GL_TEXTURE_2D, m_hColorTextures[i]);
		glGenerateMipmapEXT(GL_TEXTURE_2D);
	}
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	Destroy
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
bool CRenderTarget::Destroy()
{
	if (m_bReady)
	{
		m_bReady = false;

		for (int i = 0; i < m_NumColorTextures; i++)
			glDeleteTextures(1, &m_hColorTextures[i]);

		glDeleteTextures(1, &m_hDepthTexture);

		glDeleteRenderbuffersEXT(1, &m_hDepthBuffer); NGraphicsKit::CheckError();
		glDeleteFramebuffersEXT(1, &m_hFrameBuffer); NGraphicsKit::CheckError();

		ms_TotalMemoryUsage -= m_MemoryUsage;
		m_MemoryUsage = 0;
	}

	Reset();

	return true;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	BindColorTexture
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void CRenderTarget::BindColorTexture(int iUnit, int iTexture) const
{
	glActiveTextureARB(GL_TEXTURE0 + iUnit);
	glBindTexture(GL_TEXTURE_2D, m_hColorTextures[iTexture]);
	NGraphicsKit::CheckError();
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	BindDepthTexture
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void CRenderTarget::BindDepthTexture(int iUnit) const
{
	glActiveTextureARB(GL_TEXTURE0 + iUnit);
	glBindTexture(GL_TEXTURE_2D, m_hDepthTexture);
	NGraphicsKit::CheckError();
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	GetBytesPerPixel
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
int NFramework::CRenderTarget::GetBytesPerPixel(EColorFormat f)
{
	switch (f)
	{
		case NGraphicsKit::FORMAT_LUMINANCE8:		return 1;
		case NGraphicsKit::FORMAT_RGB8:				return 4;
		case NGraphicsKit::FORMAT_RGBA8:			return 4;
		case NGraphicsKit::FORMAT_LUMINANCE16F:		return 2;
		case NGraphicsKit::FORMAT_LUMINANCE32F:		return 4;
		case NGraphicsKit::FORMAT_RGB16F:			return 4*2;
		case NGraphicsKit::FORMAT_RGB32F:			return 4*4;
		case NGraphicsKit::FORMAT_RGBA16F:			return 4*2;
		case NGraphicsKit::FORMAT_RGBA32F:			return 4*4;
		default:									return 0;
	}
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	GetBytesPerPixel
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
int NFramework::CRenderTarget::GetBytesPerPixel(EDepthFormat f)
{
	switch (f)
	{
		case NGraphicsKit::FORMAT_DEPTH16: 			return 2;
		case NGraphicsKit::FORMAT_DEPTH24: 			return 4;
		case NGraphicsKit::FORMAT_DEPTH32: 			return 4;
		case NGraphicsKit::FORMAT_DEPTH24_STENCIL8:	return 4;
		default:									return 0;
	}
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	GetTotalMemoryUsage
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
int NFramework::CRenderTarget::GetTotalMemoryUsage()
{
	return ms_TotalMemoryUsage;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	Reset
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void NFramework::CRenderTarget::Reset()
{
	m_bReady = false;
	m_Width = 0;
	m_Height = 0;
	m_MemoryUsage = 0;
	m_NumColorTextures = 0;

	m_hFrameBuffer = 0;
	m_hDepthBuffer = 0;
	m_hDepthTexture = 0;
	m_hStencilBuffer = 0;
	m_DepthFormat = NGraphicsKit::FORMAT_DEPTH_UNDEFINED;

	MemFill(m_hColorTextures, 0, sizeof m_hColorTextures);
}
