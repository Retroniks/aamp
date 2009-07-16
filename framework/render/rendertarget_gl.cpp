// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// File: rendertarget_gl.cpp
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
	RD_CHECKERRORS();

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

	glGenFramebuffersEXT(1, &m_hRenderTarget);

	m_bReady = true;

	return true;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	AddColorTexture
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
bool CRenderTarget::AddColorTexture(EFmtColor Fmt, ETexFilter Filter, ETexClamp Clamp)
{
	if (m_hRenderTarget == 0 || m_nColorTextures >= MAX_COLOR_TEXTURES)
		return false;

	int glFmt = CRenderDevice::TranslateFmtColor(Fmt);
	int glClamp = CRenderDevice::TranslateTexClamp(Clamp);

	int i = m_nColorTextures++;

	glBindFramebufferEXT(GL_FRAMEBUFFER_EXT, m_hRenderTarget);

	glGenTextures(1, &m_hColorTextures[i]);
	glBindTexture(GL_TEXTURE_2D, m_hColorTextures[i]);
	glTexImage2D(GL_TEXTURE_2D, 0, glFmt, m_Width, m_Height, 0, GL_RGBA, GL_UNSIGNED_BYTE, 0x0);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, glClamp);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, glClamp);

	switch (Filter)
	{
		case RD_FILTER_NEAREST:
			glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
			glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
			break;
		case RD_FILTER_BILINEAR:
			glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
			glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
			break;
		case RD_FILTER_TRILINEAR:
			glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
			glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
			break;
		default:
			F_BREAKPOINT();
	}

//	if (MinFilter == RD_FILTER_TRILINEAR || MaxFilter == RD_FILTER_TRILINEAR)
//		glGenerateMipmapEXT(GL_TEXTURE_2D);

	glBindTexture(GL_TEXTURE_2D, 0);
	glFramebufferTexture2DEXT(GL_FRAMEBUFFER_EXT, GL_COLOR_ATTACHMENT0_EXT+i, GL_TEXTURE_2D, m_hColorTextures[i], 0);

	if (!CheckStatus())
		return false;

	glBindFramebufferEXT(GL_FRAMEBUFFER_EXT, 0);

	m_MemoryUsage += m_Width * m_Height * GetBytesPerPixel(Fmt);
	ms_TotalMemoryUsage += m_MemoryUsage;

	return true;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	AddDepthTexture
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
bool CRenderTarget::AddDepthTexture(EFmtDepth Fmt, ETexFilter Filter, ETexClamp Clamp, bool bShadowMap)
{
	if (m_hRenderTarget == 0 || Fmt == -1)
		return false;

	int glFmt = CRenderDevice::TranslateFmtDepth(Fmt);
	int glClamp = CRenderDevice::TranslateTexClamp(Clamp);

	glBindFramebufferEXT(GL_FRAMEBUFFER_EXT, m_hRenderTarget);

	glGenTextures(1, &m_hDepthTexture);
	glBindTexture(GL_TEXTURE_2D, m_hDepthTexture);

	if (Fmt == RD_ZFMT_Z24_S8)
		glTexImage2D(GL_TEXTURE_2D, 0, glFmt, m_Width, m_Height, 0, GL_DEPTH_STENCIL_EXT, GL_UNSIGNED_INT_24_8_EXT, 0x0);
	else
		glTexImage2D(GL_TEXTURE_2D, 0, glFmt, m_Width, m_Height, 0, GL_DEPTH_COMPONENT, GL_UNSIGNED_BYTE, 0x0);

	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, glClamp);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, glClamp);
	glTexParameteri(GL_TEXTURE_2D, GL_DEPTH_TEXTURE_MODE_ARB, GL_LUMINANCE);

	switch (Filter)
	{
		case RD_FILTER_NEAREST:
			glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
			glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
			break;
		case RD_FILTER_BILINEAR:
			glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
			glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
			break;
		case RD_FILTER_TRILINEAR:
			glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
			glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
			break;
		default:
			F_BREAKPOINT();
	}

	if (bShadowMap)
	{
		glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_COMPARE_FUNC, GL_LEQUAL);
		glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_COMPARE_MODE_ARB, GL_COMPARE_R_TO_TEXTURE_ARB);
	}

	glBindTexture(GL_TEXTURE_2D, 0);

	glFramebufferTexture2DEXT(GL_FRAMEBUFFER_EXT, GL_DEPTH_ATTACHMENT_EXT, GL_TEXTURE_2D, m_hDepthTexture, 0);
	if (Fmt == RD_ZFMT_Z24_S8)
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

	m_FmtDepth = Fmt;
	m_MemoryUsage += m_Width * m_Height * GetBytesPerPixel(Fmt);
	ms_TotalMemoryUsage += m_MemoryUsage;

	return true;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	AddDepthBuffer
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
bool CRenderTarget::AddDepthBuffer(EFmtDepth Fmt)
{
	if (m_hRenderTarget == 0 || Fmt == -1)
		return false;

	int glFmt = CRenderDevice::TranslateFmtDepth(Fmt);

	glBindFramebufferEXT(GL_FRAMEBUFFER_EXT, m_hRenderTarget);

	glGenRenderbuffersEXT(1, &m_hDepthBuffer);
	glBindRenderbufferEXT(GL_RENDERBUFFER_EXT, m_hDepthBuffer);
	glRenderbufferStorageEXT(GL_RENDERBUFFER_EXT, glFmt, m_Width, m_Height);

	glFramebufferRenderbufferEXT(GL_FRAMEBUFFER_EXT, GL_DEPTH_ATTACHMENT_EXT, GL_RENDERBUFFER_EXT, m_hDepthBuffer);
	if (Fmt == RD_ZFMT_Z24_S8)
		glFramebufferRenderbufferEXT(GL_FRAMEBUFFER_EXT, GL_STENCIL_ATTACHMENT_EXT, GL_RENDERBUFFER_EXT, m_hDepthBuffer);

	if (!CheckStatus())
		return false;

	glBindFramebufferEXT(GL_FRAMEBUFFER_EXT, 0);

	m_FmtDepth = Fmt;
	m_MemoryUsage += m_Width * m_Height * GetBytesPerPixel(Fmt);
	ms_TotalMemoryUsage += m_MemoryUsage;

	return true;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	ShareDepthBuffer
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
bool NFramework::CRenderTarget::AddSharedDepthBuffer(CRenderTarget &Rt)
{
	if (m_hRenderTarget == 0 || Rt.m_FmtDepth == -1)
		return false;

	glBindFramebufferEXT(GL_FRAMEBUFFER_EXT, m_hRenderTarget);

	if (Rt.HasDepthBuffer())
	{
		m_FmtDepth = Rt.m_FmtDepth;
		m_hDepthBuffer = Rt.m_hDepthBuffer;

		glFramebufferRenderbufferEXT(GL_FRAMEBUFFER_EXT, GL_DEPTH_ATTACHMENT_EXT, GL_RENDERBUFFER_EXT, Rt.m_hDepthBuffer);
		if (Rt.m_FmtDepth == RD_ZFMT_Z24_S8)
			glFramebufferRenderbufferEXT(GL_FRAMEBUFFER_EXT, GL_STENCIL_ATTACHMENT_EXT, GL_RENDERBUFFER_EXT, Rt.m_hDepthBuffer);
	}
	else if (Rt.HasDepthTexture())
	{
		m_FmtDepth = Rt.m_FmtDepth;
		m_hDepthTexture = Rt.m_hDepthTexture;

		glFramebufferTexture2DEXT(GL_FRAMEBUFFER_EXT, GL_DEPTH_ATTACHMENT_EXT, GL_TEXTURE_2D, Rt.m_hDepthTexture, 0);
		if (Rt.m_FmtDepth == RD_ZFMT_Z24_S8)
			glFramebufferTexture2DEXT(GL_FRAMEBUFFER_EXT, GL_STENCIL_ATTACHMENT_EXT, GL_TEXTURE_2D, Rt.m_hDepthTexture, 0);
	}

	if (!CheckStatus())
		return false;

	glBindFramebufferEXT(GL_FRAMEBUFFER_EXT, 0);

	return true;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	AddStencilBuffer
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
bool NFramework::CRenderTarget::AddStencilBuffer()
{
	if (m_hRenderTarget == 0)
		return false;

	glBindFramebufferEXT(GL_FRAMEBUFFER_EXT, m_hRenderTarget);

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
	for (int i = 0; i < m_nColorTextures; i++)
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

		for (int i = 0; i < m_nColorTextures; i++)
			glDeleteTextures(1, &m_hColorTextures[i]);

		glDeleteTextures(1, &m_hDepthTexture);

		glDeleteRenderbuffersEXT(1, &m_hDepthBuffer);
		glDeleteFramebuffersEXT(1, &m_hRenderTarget);

		ms_TotalMemoryUsage -= m_MemoryUsage;
		m_MemoryUsage = 0;
	}

	Reset();

	return true;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	GetBytesPerPixel
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
int NFramework::CRenderTarget::GetBytesPerPixel(EFmtColor f)
{
	switch (f)
	{
		case RD_FMT_LUMINANCE8:		return 1;
		case RD_FMT_RGBA8:			return 4;
		case RD_FMT_RGB10_A2:		return 4;
		case RD_FMT_LUMINANCE16F:	return 2;
		case RD_FMT_LUMINANCE32F:	return 4;
		case RD_FMT_RGBA16F:		return 4*2;
		case RD_FMT_RGBA32F:		return 4*4;
		default:					return 0;
	}
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	GetBytesPerPixel
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
int NFramework::CRenderTarget::GetBytesPerPixel(EFmtDepth f)
{
	switch (f)
	{
		case RD_ZFMT_Z16: 		return 2;
		case RD_ZFMT_Z24: 		return 4;
		case RD_ZFMT_Z32: 		return 4;
		case RD_ZFMT_Z24_S8:	return 4;
		default:				return 0;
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
	m_nColorTextures = 0;

	m_hRenderTarget = 0;
	m_hDepthBuffer = 0;
	m_hDepthTexture = 0;
	m_hStencilBuffer = 0;
	m_FmtDepth = (EFmtDepth)-1;

	MemFill(m_hColorTextures, 0, sizeof m_hColorTextures);
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Name:		GetColorTexture
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
CTexture* NFramework::CRenderTarget::GetColorTexture(int iIndex)
{
	if (iIndex >= m_nColorTextures)
		return 0x0;

	m_ColorTextures[iIndex] = CTexture();
	m_ColorTextures[iIndex].m_Width = m_Width;
	m_ColorTextures[iIndex].m_Height = m_Height;
	m_ColorTextures[iIndex].m_bOwner = false;
	m_ColorTextures[iIndex].m_hTexture = m_hColorTextures[iIndex];

	return &m_ColorTextures[iIndex];
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Name:		GetDepthTexture
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
CTexture* NFramework::CRenderTarget::GetDepthTexture()
{
	if (m_hDepthTexture == 0)
		return 0x0;

	m_DepthTexture = CTexture();
	m_DepthTexture.m_Width = m_Width;
	m_DepthTexture.m_Height = m_Height;
	m_DepthTexture.m_bOwner = false;
	m_DepthTexture.m_hTexture = m_hDepthTexture;

	return &m_DepthTexture;
}
