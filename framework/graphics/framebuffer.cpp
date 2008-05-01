// ----------------------------------------------------------------
// File: framebuffer.cpp
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#include <glew/glew.h>

#include <framework/base/libc.h>
#include <framework/base/system.h>
#include "framebuffer.h"
#include "graphics.h"

using namespace NFramework;

// ----------------------------------------------------------------
// Name:		None
// Description: None
// ----------------------------------------------------------------
CFramebuffer::CFramebuffer()
{
	m_Ready = false;

	m_hFrameBuffer = 0;
	m_hDepthBuffer = 0;
	m_hDepthTexture = 0;

	MemFill(m_hColorTextures, 0, sizeof m_hColorTextures);
}

// ----------------------------------------------------------------
// Name:		None
// Description: None
// ----------------------------------------------------------------
CFramebuffer::~CFramebuffer()
{
	Destroy();
}

// ----------------------------------------------------------------
// Name:		CheckStatus
// Description: None
// ----------------------------------------------------------------
bool CFramebuffer::CheckStatus()
{
	NGraphics::CheckError();

	int Status = glCheckFramebufferStatusEXT(GL_FRAMEBUFFER_EXT);

	Assert(Status == GL_FRAMEBUFFER_COMPLETE_EXT);

	if (Status == GL_FRAMEBUFFER_COMPLETE_EXT)
		return true;
	else if (Status == GL_FRAMEBUFFER_UNSUPPORTED_EXT)
		return false;

	Breakpoint();
	return false;
}

// ----------------------------------------------------------------
// Name:		Create
// Description: None
// ----------------------------------------------------------------
bool CFramebuffer::Create(int Width, int Height)
{
	m_Width = Width;
	m_Height = Height;

	glGenFramebuffersEXT(1, &m_hFrameBuffer);

	m_Ready = true;

	return true;
}

// ----------------------------------------------------------------
// Name:		AddColorTexture
// Description: None
// ----------------------------------------------------------------
bool CFramebuffer::AddColorTexture(EFormat Format, EFilter MinFilter, EFilter MagFilter, EWrapMode Wrap)
{
	int i = -1;
	for (int j = 0; j < MAX_COLOR_TEXTURES; j++)
		if (m_hColorTextures[j] == 0)
		{
			i = j;
			break;
		}

	if (m_hFrameBuffer == 0 || i == -1)
		return false;

	glBindFramebufferEXT(GL_FRAMEBUFFER_EXT, m_hFrameBuffer);

	glGenTextures(1, &m_hColorTextures[i]);
	glBindTexture(GL_TEXTURE_2D, m_hColorTextures[i]);
	glTexImage2D(GL_TEXTURE_2D, 0, Format, m_Width, m_Height, 0, GL_RGBA, GL_UNSIGNED_BYTE, 0x0);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, Wrap);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, Wrap);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, MinFilter);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, MagFilter);

	if (MinFilter == FILTER_NEAREST_MIPMAP ||  MinFilter == FILTER_LINEAR_MIPMAP)
		glGenerateMipmapEXT(GL_TEXTURE_2D);

	glBindTexture(GL_TEXTURE_2D, 0);
	glFramebufferTexture2DEXT(GL_FRAMEBUFFER_EXT, GL_COLOR_ATTACHMENT0_EXT+i, GL_TEXTURE_2D, m_hColorTextures[i], 0);

	if (!CheckStatus())
		return false;

	glBindFramebufferEXT(GL_FRAMEBUFFER_EXT, 0);

	return true;
}

// ----------------------------------------------------------------
// Name:		AddDepthTexture
// Description: None
// ----------------------------------------------------------------
bool CFramebuffer::AddDepthTexture(EFormat Format, EFilter MinFilter, EFilter MagFilter, EWrapMode Wrap, bool IsShadowMap)
{
	if (m_hFrameBuffer == 0)
		return false;

	glBindFramebufferEXT(GL_FRAMEBUFFER_EXT, m_hFrameBuffer);

	glGenTextures(1, &m_hDepthTexture);
	glBindTexture(GL_TEXTURE_2D, m_hDepthTexture);

	if (Format == FORMAT_DEPTH24_STENCIL8)
		glTexImage2D(GL_TEXTURE_2D, 0, Format, m_Width, m_Height, 0, GL_DEPTH_STENCIL_EXT, GL_UNSIGNED_BYTE, 0x0);
	else
		glTexImage2D(GL_TEXTURE_2D, 0, Format, m_Width, m_Height, 0, GL_DEPTH_COMPONENT, GL_UNSIGNED_BYTE, 0x0);

	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, Wrap);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, Wrap);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, MinFilter);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, MagFilter);
	glTexParameteri(GL_TEXTURE_2D, GL_DEPTH_TEXTURE_MODE_ARB, GL_LUMINANCE);

	if (IsShadowMap)
	{
		glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_COMPARE_MODE_ARB, GL_COMPARE_R_TO_TEXTURE_ARB);
		glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_COMPARE_FUNC, GL_LEQUAL);
	}
	
	glBindTexture(GL_TEXTURE_2D, 0);

	glFramebufferTexture2DEXT(GL_FRAMEBUFFER_EXT, GL_DEPTH_ATTACHMENT_EXT, GL_TEXTURE_2D, m_hDepthTexture, 0);

	if (Format == FORMAT_DEPTH24_STENCIL8)
		glFramebufferRenderbufferEXT(GL_FRAMEBUFFER_EXT, GL_STENCIL_ATTACHMENT_EXT, GL_RENDERBUFFER_EXT, m_hDepthBuffer);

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

	NGraphics::CheckError();

	return true;
}

// ----------------------------------------------------------------
// Name:		AddDepthBuffer
// Description: None
// ----------------------------------------------------------------
bool CFramebuffer::AddDepthBuffer(EFormat Format)
{
	if (m_hFrameBuffer == 0)
		return false;

	glBindFramebufferEXT(GL_FRAMEBUFFER_EXT, m_hFrameBuffer);

	glGenRenderbuffersEXT(1, &m_hDepthBuffer);
	glBindRenderbufferEXT(GL_RENDERBUFFER_EXT, m_hDepthBuffer);
	glRenderbufferStorageEXT(GL_RENDERBUFFER_EXT, Format, m_Width, m_Height);
	glFramebufferRenderbufferEXT(GL_FRAMEBUFFER_EXT, GL_DEPTH_ATTACHMENT_EXT, GL_RENDERBUFFER_EXT, m_hDepthBuffer);

	if (Format == FORMAT_DEPTH24_STENCIL8)
		glFramebufferRenderbufferEXT(GL_FRAMEBUFFER_EXT, GL_STENCIL_ATTACHMENT_EXT, GL_RENDERBUFFER_EXT, m_hDepthBuffer);

	if (!CheckStatus())
		return false;

	glBindFramebufferEXT(GL_FRAMEBUFFER_EXT, 0);

	return true;
}

// ----------------------------------------------------------------
// Name:		GenerateMipmaps
// Description: None
// ----------------------------------------------------------------
void NFramework::CFramebuffer::GenerateMipmaps()
{
	for (int i = 0; i < MAX_COLOR_TEXTURES && m_hColorTextures[i] != 0; i++)
	{
		glBindTexture(GL_TEXTURE_2D, m_hColorTextures[i]);
		glGenerateMipmapEXT(GL_TEXTURE_2D);
	}
}

// ----------------------------------------------------------------
// Name:		Destroy
// Description: None
// ----------------------------------------------------------------
bool CFramebuffer::Destroy()
{
	if (m_Ready)
	{
		Release();

		for (int i = 0; i < MAX_COLOR_TEXTURES; i++)
			glDeleteTextures(1, &m_hColorTextures[i]);

		glDeleteTextures(1, &m_hDepthTexture);

		glDeleteRenderbuffersEXT(1, &m_hDepthBuffer); NGraphics::CheckError();
		glDeleteFramebuffersEXT(1, &m_hFrameBuffer); NGraphics::CheckError();

		m_Ready = false;
	}

	return true;
}

// ----------------------------------------------------------------
// Name:		Bind
// Description: None
// ----------------------------------------------------------------
void CFramebuffer::Bind()
{
	glViewport(0, 0, m_Width, m_Height);
	glBindFramebufferEXT(GL_FRAMEBUFFER_EXT, m_hFrameBuffer);

	if (!HasColorTexture())
	{
		glDrawBuffer(GL_NONE);
		glReadBuffer(GL_NONE);
	}

	NGraphics::CheckError();
}

// ----------------------------------------------------------------
// Name:		Release
// Description: None
// ----------------------------------------------------------------
void CFramebuffer::Release()
{
	glBindFramebufferEXT(GL_FRAMEBUFFER_EXT, 0);

	if (!HasColorTexture())
	{
		glDrawBuffer(GL_BACK);
		glReadBuffer(GL_BACK);
	}

	NGraphics::RestoreViewport();
	NGraphics::CheckError();
}

// ----------------------------------------------------------------
// Name:		BindColorTexture
// Description: None
// ----------------------------------------------------------------
void CFramebuffer::BindColorTexture(int Unit, int i)
{
	glActiveTextureARB(GL_TEXTURE0 + Unit);
	glBindTexture(GL_TEXTURE_2D, m_hColorTextures[i]);
	NGraphics::CheckError();
}

// ----------------------------------------------------------------
// Name:		BindDepthTexture
// Description: None
// ----------------------------------------------------------------
void CFramebuffer::BindDepthTexture(int Unit)
{
	glActiveTextureARB(GL_TEXTURE0 + Unit);
	glBindTexture(GL_TEXTURE_2D, m_hDepthTexture);
	NGraphics::CheckError();
}

// ----------------------------------------------------------------
// Name:		SetDrawBuffer
// Description: None
// ----------------------------------------------------------------
void CFramebuffer::SetDrawBuffer(int i)
{
	glDrawBuffer(GL_COLOR_ATTACHMENT0_EXT+i);
	NGraphics::CheckError();
}

// ----------------------------------------------------------------
// Name:		SetReadBuffer
// Description: None
// ----------------------------------------------------------------
void CFramebuffer::SetReadBuffer(int i)
{
	glReadBuffer(GL_COLOR_ATTACHMENT0_EXT+i);
	NGraphics::CheckError();
}
