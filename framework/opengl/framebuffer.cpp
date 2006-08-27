// ----------------------------------------------------------------
// File: framebuffer.cpp
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#include "framebuffer.h"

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

	NFoo::MemorySet(m_hColorBuffer, 0, sizeof m_hColorBuffer);
}

// ----------------------------------------------------------------
// Name:		None
// Description: None
// ----------------------------------------------------------------
CFramebuffer::~CFramebuffer()
{
}

// ----------------------------------------------------------------
// Name:		CheckStatus
// Description: None
// ----------------------------------------------------------------
bool CFramebuffer::CheckStatus()
{
	NOpenGL::CheckError();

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
bool CFramebuffer::Create(int Target, int Width, int Height)
{
	m_Width = Width;
	m_Height = Height;

	glGenFramebuffersEXT(1, &m_hFrameBuffer);

	m_Ready = true;

	return true;
}

// ----------------------------------------------------------------
// Name:		AddColorBuffer
// Description: None
// ----------------------------------------------------------------
bool CFramebuffer::AddColorBuffer(int Format, int MinFilter, int MagFilter, int Wrap)
{
	int i = -1;
	for (int j = 0; j < 16; j++)
		if (m_hColorBuffer[j] == 0)
		{
			i = j;
			break;
		}

	if (m_hFrameBuffer == 0 || i == -1)
		return false;

	glBindFramebufferEXT(GL_FRAMEBUFFER_EXT, m_hFrameBuffer);

	glGenTextures(1, &m_hColorBuffer[i]);
	glBindTexture(GL_TEXTURE_2D, m_hColorBuffer[i]);
	glTexImage2D(GL_TEXTURE_2D, 0, Format, m_Width, m_Height, 0, GL_RGBA, GL_UNSIGNED_BYTE, 0x0);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, Wrap);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, Wrap);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, MinFilter);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, MagFilter);
	glBindTexture(GL_TEXTURE_2D, 0);
	glFramebufferTexture2DEXT(GL_FRAMEBUFFER_EXT, GL_COLOR_ATTACHMENT0_EXT+i, GL_TEXTURE_2D, m_hColorBuffer[i], 0);

	glBindFramebufferEXT(GL_FRAMEBUFFER_EXT, 0);

	if (!CheckStatus())
		return false;

	return true;
}

// ----------------------------------------------------------------
// Name:		AddDepthBuffer
// Description: None
// ----------------------------------------------------------------
bool CFramebuffer::AddDepthBuffer(int Bits)
{
	if (m_hFrameBuffer == 0)
		return false;

	if (Bits != 16 && Bits != 24)
		return false;

	int DepthComponent = (Bits == 16) ? GL_DEPTH_COMPONENT16 : GL_DEPTH_COMPONENT24;

	glBindFramebufferEXT(GL_FRAMEBUFFER_EXT, m_hFrameBuffer);

	glGenRenderbuffersEXT(1, &m_hDepthBuffer);
	glBindRenderbufferEXT(GL_RENDERBUFFER_EXT, m_hDepthBuffer);
	glRenderbufferStorageEXT(GL_RENDERBUFFER_EXT, DepthComponent, m_Width, m_Height);
	glFramebufferRenderbufferEXT(GL_FRAMEBUFFER_EXT, GL_DEPTH_ATTACHMENT_EXT, GL_RENDERBUFFER_EXT, m_hDepthBuffer);

	glBindFramebufferEXT(GL_FRAMEBUFFER_EXT, 0);

	if (!CheckStatus())
		return false;

	return true;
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

		for (int i = 0; i < 16; i++)
			glDeleteTextures(1, &m_hColorBuffer[i]);

		glDeleteRenderbuffersEXT(1, &m_hDepthBuffer); NOpenGL::CheckError();
		glDeleteFramebuffersEXT(1, &m_hFrameBuffer); NOpenGL::CheckError();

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
	glBindTexture(GL_TEXTURE_2D, 0);
	glBindFramebufferEXT(GL_FRAMEBUFFER_EXT, m_hFrameBuffer);
}

// ----------------------------------------------------------------
// Name:		BindTexture
// Description: None
// ----------------------------------------------------------------
void CFramebuffer::BindTexture(int i)
{
	glBindTexture(GL_TEXTURE_2D, m_hColorBuffer[i]);
}

// ----------------------------------------------------------------
// Name:		BindTextureToUnit
// Description: None
// ----------------------------------------------------------------
void CFramebuffer::BindTextureToUnit(int Unit, int i)
{
	glActiveTextureARB(GL_TEXTURE0 + Unit);
	glBindTexture(GL_TEXTURE_2D, m_hColorBuffer[i]);
	glActiveTextureARB(GL_TEXTURE0);
}

// ----------------------------------------------------------------
// Name:		Release
// Description: None
// ----------------------------------------------------------------
void CFramebuffer::Release()
{
	glBindFramebufferEXT(GL_FRAMEBUFFER_EXT, 0);
	NOpenGL::RestoreViewport();
}

// ----------------------------------------------------------------
// Name:		SetDrawBuffer
// Description: None
// ----------------------------------------------------------------
void CFramebuffer::SetDrawBuffer(int i)
{
	glDrawBuffer(GL_COLOR_ATTACHMENT0_EXT+i);
	NOpenGL::CheckError();
}

// ----------------------------------------------------------------
// Name:		SetReadBuffer
// Description: None
// ----------------------------------------------------------------
void CFramebuffer::SetReadBuffer(int i)
{
	glReadBuffer(GL_COLOR_ATTACHMENT0_EXT+i);
	NOpenGL::CheckError();
}
