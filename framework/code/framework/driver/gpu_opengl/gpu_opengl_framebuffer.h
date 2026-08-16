// ----------------------------------------------------------------
// File: gpu_opengl_framebuffer.h
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#pragma once

#include <framework/graphics/gpu/gpu_framebuffer.h>
#include <framework/graphics/gpu/gpu_resource.h>
#include "gpu_opengl_texture.h"

// ----------------------------------------------------------------
// Class:		FGpuFramebuffer_OpenGL
// Description:	Framebuffer object resource
// ----------------------------------------------------------------
class FGpuFramebuffer_OpenGL : public FGpuNativeResource
{
public:
	FGpuFramebuffer_OpenGL(FGpuContext_OpenGL* pContext, FGpuFramebuffer* pFramebuffer);
	virtual ~FGpuFramebuffer_OpenGL();

	// Enqueue for deletion
	virtual void Release() override final;

	// Bind the FBO and reattach color textures at the given mip level and layer
	void Bind(int ColorAttachmentMipLevel, int ColorAttachmentLayer);

private:
	void CheckStatus();

private:
	GLuint m_hFramebufferGL = 0;
	FGpuFramebuffer* m_pFramebuffer = nullptr;
	FGpuContext_OpenGL* m_pContext;
};
