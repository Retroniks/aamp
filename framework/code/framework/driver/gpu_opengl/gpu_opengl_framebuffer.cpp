// ----------------------------------------------------------------
// File: gpu_opengl_framebuffer.cpp
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#include <glad/gl.h>
#include "gpu_opengl_context.h"
#include "gpu_opengl_framebuffer.h"
#include "gpu_opengl_texture.h"

// ----------------------------------------------------------------
// Function:	FGpuFramebuffer_OpenGL
// Description:	N/A
// ----------------------------------------------------------------
FGpuFramebuffer_OpenGL::FGpuFramebuffer_OpenGL(FGpuContext_OpenGL* pContext, FGpuFramebuffer* pFramebuffer) : m_pFramebuffer(pFramebuffer), m_pContext(pContext)
{
	glGenFramebuffers(1, &m_hFramebufferGL);
	glBindFramebuffer(GL_FRAMEBUFFER, m_hFramebufferGL);

	const int nColorAttachments = pFramebuffer->GetNumColorAttachments();

	// Attach color textures
	for (int i = 0; i < nColorAttachments; i++)
	{
		FGpuTexture_OpenGL* pTextureGL = static_cast<FGpuTexture_OpenGL*>(pFramebuffer->GetColorAttachment(i));
		if (pTextureGL->GetType() == F_GPU_TEXTURE_2D)
			glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0 + i, GL_TEXTURE_2D, pTextureGL->GetTextureGL(), 0);
		else
			glFramebufferTextureLayer(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0 + i, pTextureGL->GetTextureGL(), 0, 0);
	}

	// Attach depth texture
	if (pFramebuffer->GetDepthAttachment())
	{
		FGpuTexture_OpenGL* pTextureGL = static_cast<FGpuTexture_OpenGL*>(pFramebuffer->GetDepthAttachment());
		if (pTextureGL->GetType() == F_GPU_TEXTURE_2D)
		{
			glFramebufferTexture2D(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT, GL_TEXTURE_2D, pTextureGL->GetTextureGL(), 0);
			if (pTextureGL->GetFormat() == F_GPU_TEXTURE_FORMAT_Z24_S8)
				glFramebufferTexture2D(GL_FRAMEBUFFER, GL_STENCIL_ATTACHMENT, GL_TEXTURE_2D, pTextureGL->GetTextureGL(), 0);
		}
		else
		{
			glFramebufferTextureLayer(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT, pTextureGL->GetTextureGL(), 0, 0);
			if (pTextureGL->GetFormat() == F_GPU_TEXTURE_FORMAT_Z24_S8)
				glFramebufferTextureLayer(GL_FRAMEBUFFER, GL_STENCIL_ATTACHMENT, pTextureGL->GetTextureGL(), 0, 0);
		}
	}

	// Depth-only FBO: disable color read/write
	if (nColorAttachments == 0)
	{
		glDrawBuffer(GL_NONE);
		glReadBuffer(GL_NONE);
	}

	CheckStatus();

	glBindFramebuffer(GL_FRAMEBUFFER, 0);

	if (nColorAttachments == 0)
	{
		glDrawBuffer(GL_BACK);
		glReadBuffer(GL_BACK);
	}
}

// ----------------------------------------------------------------
// Function:	~FGpuFramebuffer_OpenGL
// Description:	N/A
// ----------------------------------------------------------------
FGpuFramebuffer_OpenGL::~FGpuFramebuffer_OpenGL()
{
	glDeleteFramebuffers(1, &m_hFramebufferGL);
}

// ----------------------------------------------------------------
// Function:	Release
// Description:	N/A
// ----------------------------------------------------------------
void FGpuFramebuffer_OpenGL::Release()
{
	m_pContext->Delete(this);
}

// ----------------------------------------------------------------
// Function:	Bind
// Description:	Bind the FBO and reattach color textures at the given mip level
// ----------------------------------------------------------------
void FGpuFramebuffer_OpenGL::Bind(int ColorAttachmentMipLevel, int ColorAttachmentLayer)
{
	glBindFramebuffer(GL_FRAMEBUFFER, m_hFramebufferGL);

	const int nColorAttachments = m_pFramebuffer->GetNumColorAttachments();
	for (int i = 0; i < nColorAttachments; i++)
	{
		FGpuTexture_OpenGL* pTextureGL = static_cast<FGpuTexture_OpenGL*>(m_pFramebuffer->GetColorAttachment(i));
		if (pTextureGL->GetType() == F_GPU_TEXTURE_2D)
			glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0 + i, GL_TEXTURE_2D, pTextureGL->GetTextureGL(), ColorAttachmentMipLevel);
		else
			glFramebufferTextureLayer(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0 + i, pTextureGL->GetTextureGL(), ColorAttachmentMipLevel, ColorAttachmentLayer);
	}
}

// ----------------------------------------------------------------
// Function:	CheckStatus
// Description:	Assert that the framebuffer is complete
// ----------------------------------------------------------------
void FGpuFramebuffer_OpenGL::CheckStatus()
{
	F_VERIFY(glCheckFramebufferStatus(GL_FRAMEBUFFER) == GL_FRAMEBUFFER_COMPLETE);
}
