// ----------------------------------------------------------------
// File: rendertarget.cpp
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#include <framework/opengl/glew/glew.h>
#include "framebuffer.h"

using namespace NFramework;

// ----------------------------------------------------------------
// Name:		None
// Description: None
// ----------------------------------------------------------------
CFramebuffer::CFramebuffer()
{
	m_hFrameBuffer = 0;
	m_hDepthBuffer = 0;
	m_hColorBuffer = 0;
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
	int Status = glCheckFramebufferStatusEXT(GL_FRAMEBUFFER_EXT);

	if (Status == GL_FRAMEBUFFER_COMPLETE_EXT)
		return true;
	else if (Status == GL_FRAMEBUFFER_UNSUPPORTED_EXT)
		return false;

	NFoo::DebugBreak();
	return false;
}

// ----------------------------------------------------------------
// Name:		Create
// Description: None
// ----------------------------------------------------------------
bool CFramebuffer::Create(int Width, int Height)
{
	glGenFramebuffersEXT(1, &m_hFrameBuffer);
	glBindFramebufferEXT(GL_FRAMEBUFFER_EXT, m_hFrameBuffer);

	// ColorBuffer
	glGenTextures(1, &m_hColorBuffer);
	glBindTexture(GL_TEXTURE_2D, m_hColorBuffer);
	glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, Width, Height, 0, GL_RGBA, GL_UNSIGNED_BYTE, 0x0);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
	glBindTexture(GL_TEXTURE_2D, 0);
	glFramebufferTexture2DEXT(GL_FRAMEBUFFER_EXT, GL_COLOR_ATTACHMENT0_EXT, GL_TEXTURE_2D, m_hColorBuffer, 0);

	// DepthBuffer
	glGenRenderbuffersEXT(1, &m_hDepthBuffer);
	glBindRenderbufferEXT(GL_RENDERBUFFER_EXT, m_hDepthBuffer);
	glRenderbufferStorageEXT(GL_RENDERBUFFER_EXT, GL_DEPTH_COMPONENT24, Width, Height);
	glFramebufferRenderbufferEXT(GL_FRAMEBUFFER_EXT, GL_DEPTH_ATTACHMENT_EXT, GL_RENDERBUFFER_EXT, m_hDepthBuffer);

	if (!CheckStatus())
		return false;

	glBindFramebufferEXT(GL_FRAMEBUFFER_EXT, 0);

	return true;
}

// ----------------------------------------------------------------
// Name:		Destroy
// Description: None
// ----------------------------------------------------------------
bool CFramebuffer::Destroy()
{
	Release();

	glDeleteTextures(1, &m_hColorBuffer);
	glDeleteRenderbuffersEXT(1, &m_hDepthBuffer);
	glDeleteFramebuffersEXT(1, &m_hFrameBuffer);

	return true;
}

// ----------------------------------------------------------------
// Name:		Bind
// Description: None
// ----------------------------------------------------------------
void CFramebuffer::Bind()
{
	glBindTexture(GL_TEXTURE_2D, 0);
	glBindFramebufferEXT(GL_FRAMEBUFFER_EXT, m_hFrameBuffer);
}

// ----------------------------------------------------------------
// Name:		BindTexture
// Description: None
// ----------------------------------------------------------------
void CFramebuffer::BindTexture()
{
	glBindTexture(GL_TEXTURE_2D, m_hColorBuffer);
}

// ----------------------------------------------------------------
// Name:		Release
// Description: None
// ----------------------------------------------------------------
void CFramebuffer::Release()
{
	glBindFramebufferEXT(GL_FRAMEBUFFER_EXT, 0);
}
