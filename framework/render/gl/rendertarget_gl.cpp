// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// File: rendertarget_gl.cpp
//
// Copyright (C) Markus Buretorp
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

#include <sdk/glew/glew.h>

#include <framework/base/libc.h>
#include <framework/base/system.h>
#include <framework/render/rendertarget.h>
#include <framework/render/renderdevice.h>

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
	Destroy();

	m_Width = Width;
	m_Height = Height;

	glGenFramebuffersEXT(1, &m_glRenderTarget);

	m_bReady = true;

	return true;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	AddColorTexture
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
bool CRenderTarget::AddColorTexture(EFmtColor Fmt, ETexFilter Filter, ETexClamp Clamp)
{
	if (m_glRenderTarget == 0 || m_nColorTextures >= MAX_COLOR_TEXTURES)
		return false;

	int glFmt = CRenderDevice::TranslateFmtColor(Fmt);
	int glClamp = CRenderDevice::TranslateTexClamp(Clamp);

	int i = m_nColorTextures++;

	glBindFramebufferEXT(GL_FRAMEBUFFER_EXT, m_glRenderTarget);

	glGenTextures(1, &m_glColorTextures[i]);
	glBindTexture(GL_TEXTURE_2D, m_glColorTextures[i]);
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
	glFramebufferTexture2DEXT(GL_FRAMEBUFFER_EXT, GL_COLOR_ATTACHMENT0_EXT+i, GL_TEXTURE_2D, m_glColorTextures[i], 0);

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
	if (m_glRenderTarget == 0 || Fmt == -1)
		return false;

	int glFmt = CRenderDevice::TranslateFmtDepth(Fmt);
	int glClamp = CRenderDevice::TranslateTexClamp(Clamp);

	glBindFramebufferEXT(GL_FRAMEBUFFER_EXT, m_glRenderTarget);

	glGenTextures(1, &m_glDepthTexture);
	glBindTexture(GL_TEXTURE_2D, m_glDepthTexture);

	if (Fmt == RD_ZFMT_Z24_S8)
		glTexImage2D(GL_TEXTURE_2D, 0, glFmt, m_Width, m_Height, 0, GL_DEPTH_STENCIL_EXT, GL_UNSIGNED_INT_24_8_EXT, 0x0);
	else
		glTexImage2D(GL_TEXTURE_2D, 0, glFmt, m_Width, m_Height, 0, GL_DEPTH_COMPONENT, GL_UNSIGNED_BYTE, 0x0);

	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, glClamp);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, glClamp);
	glTexParameteri(GL_TEXTURE_2D, GL_DEPTH_TEXTURE_MODE, GL_LUMINANCE);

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
		glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_COMPARE_MODE, GL_COMPARE_R_TO_TEXTURE);
	}

	glBindTexture(GL_TEXTURE_2D, 0);

	glFramebufferTexture2DEXT(GL_FRAMEBUFFER_EXT, GL_DEPTH_ATTACHMENT_EXT, GL_TEXTURE_2D, m_glDepthTexture, 0);
	if (Fmt == RD_ZFMT_Z24_S8)
		glFramebufferTexture2DEXT(GL_FRAMEBUFFER_EXT, GL_STENCIL_ATTACHMENT_EXT, GL_TEXTURE_2D, m_glDepthTexture, 0);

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

	m_DepthFmt = Fmt;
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
	if (m_glRenderTarget == 0 || Fmt == -1)
		return false;

	int glFmt = CRenderDevice::TranslateFmtDepth(Fmt);

	glBindFramebufferEXT(GL_FRAMEBUFFER_EXT, m_glRenderTarget);

	glGenRenderbuffersEXT(1, &m_glDepthBuffer);
	glBindRenderbufferEXT(GL_RENDERBUFFER_EXT, m_glDepthBuffer);
	glRenderbufferStorageEXT(GL_RENDERBUFFER_EXT, glFmt, m_Width, m_Height);

	glFramebufferRenderbufferEXT(GL_FRAMEBUFFER_EXT, GL_DEPTH_ATTACHMENT_EXT, GL_RENDERBUFFER_EXT, m_glDepthBuffer);
	if (Fmt == RD_ZFMT_Z24_S8)
		glFramebufferRenderbufferEXT(GL_FRAMEBUFFER_EXT, GL_STENCIL_ATTACHMENT_EXT, GL_RENDERBUFFER_EXT, m_glDepthBuffer);

	if (!CheckStatus())
		return false;

	glBindFramebufferEXT(GL_FRAMEBUFFER_EXT, 0);

	m_DepthFmt = Fmt;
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
	if (m_glRenderTarget == 0 || Rt.m_DepthFmt == -1)
		return false;

	glBindFramebufferEXT(GL_FRAMEBUFFER_EXT, m_glRenderTarget);

	if (Rt.HasDepthBuffer())
	{
		m_DepthFmt = Rt.m_DepthFmt;
		m_glDepthBuffer = Rt.m_glDepthBuffer;

		glFramebufferRenderbufferEXT(GL_FRAMEBUFFER_EXT, GL_DEPTH_ATTACHMENT_EXT, GL_RENDERBUFFER_EXT, Rt.m_glDepthBuffer);
		if (Rt.m_DepthFmt == RD_ZFMT_Z24_S8)
			glFramebufferRenderbufferEXT(GL_FRAMEBUFFER_EXT, GL_STENCIL_ATTACHMENT_EXT, GL_RENDERBUFFER_EXT, Rt.m_glDepthBuffer);
	}
	else if (Rt.HasDepthTexture())
	{
		m_DepthFmt = Rt.m_DepthFmt;
		m_glDepthTexture = Rt.m_glDepthTexture;

		glFramebufferTexture2DEXT(GL_FRAMEBUFFER_EXT, GL_DEPTH_ATTACHMENT_EXT, GL_TEXTURE_2D, Rt.m_glDepthTexture, 0);
		if (Rt.m_DepthFmt == RD_ZFMT_Z24_S8)
			glFramebufferTexture2DEXT(GL_FRAMEBUFFER_EXT, GL_STENCIL_ATTACHMENT_EXT, GL_TEXTURE_2D, Rt.m_glDepthTexture, 0);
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
	if (m_glRenderTarget == 0)
		return false;

	glBindFramebufferEXT(GL_FRAMEBUFFER_EXT, m_glRenderTarget);

	glGenRenderbuffersEXT(1, &m_glStencilBuffer);
	glBindRenderbufferEXT(GL_RENDERBUFFER_EXT, m_glStencilBuffer);
	glRenderbufferStorageEXT(GL_RENDERBUFFER_EXT, GL_STENCIL_INDEX, m_Width, m_Height);

	glFramebufferRenderbufferEXT(GL_FRAMEBUFFER_EXT, GL_STENCIL_ATTACHMENT_EXT, GL_RENDERBUFFER_EXT, m_glStencilBuffer);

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
		glBindTexture(GL_TEXTURE_2D, m_glColorTextures[i]);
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
			glDeleteTextures(1, &m_glColorTextures[i]);

		glDeleteTextures(1, &m_glDepthTexture);

		glDeleteRenderbuffersEXT(1, &m_glDepthBuffer);
		glDeleteFramebuffersEXT(1, &m_glRenderTarget);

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
		case RD_FMT_R8:		return 1;
		case RD_FMT_RGBA8:			return 4;
		case RD_FMT_RGB10_A2:		return 4;
		case RD_FMT_R16F:	return 2;
		case RD_FMT_R32F:	return 4;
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

	m_glRenderTarget = 0;
	m_glDepthBuffer = 0;
	m_glDepthTexture = 0;
	m_glStencilBuffer = 0;
	m_DepthFmt = -1;

	MemZero(m_glColorTextures, sizeof(m_glColorTextures));
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	GetColorTexture
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
CTexture* NFramework::CRenderTarget::GetColorTexture(int iIndex)
{
	if (iIndex >= m_nColorTextures)
		return 0x0;

	m_ColorTextures[iIndex].m_glTexture = m_glColorTextures[iIndex];
	m_ColorTextures[iIndex].m_Width = m_Width;
	m_ColorTextures[iIndex].m_Height = m_Height;
	m_ColorTextures[iIndex].m_bOwner = false;

	return &m_ColorTextures[iIndex];
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	GetDepthTexture
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
CTexture* NFramework::CRenderTarget::GetDepthTexture()
{
	if (m_glDepthTexture == 0)
		return 0x0;

	m_DepthTexture.m_glTexture = m_glDepthTexture;
	m_DepthTexture.m_Width = m_Width;
	m_DepthTexture.m_Height = m_Height;
	m_DepthTexture.m_bOwner = false;

	return &m_DepthTexture;
}
