// ----------------------------------------------------------------
// File: gpu_opengl_texture.h
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#pragma once

#include <framework/graphics/gpu/gpu_texture.h>
#include "gpu_opengl_translation.h"

class FGpuContext_OpenGL;

// ----------------------------------------------------------------
// Class:		FGpuTexture_OpenGL
// Description:	N/A
// ----------------------------------------------------------------
class FGpuTexture_OpenGL : public FGpuTexture
{
public:
	FGpuTexture_OpenGL(FGpuContext_OpenGL* pContext, const FGpuTextureDesc& Desc);
	virtual ~FGpuTexture_OpenGL();

	// Enqueue for deletion
	virtual void Release() override final;

	// Create the GL texture object (must be called on the GL thread)
	void Realize();
	// Update texture data for a specific mip level and layer
	void UpdateData(const void* pData, int MipLevel, int Layer);
	// Update a sub-region of a texture at the given mip level and layer
	void UpdateSubData(const void* pData, int x, int y, int Width, int Height, int MipLevel, int Layer);
	// Read a mip level of a 2D texture or cubemap face in OpenGL row order, false for array and 3D textures (must be on GL thread)
	bool ReadData(void* pData, int MipLevel, int Layer) const;

	// Returns the GL texture handle
	GLuint GetTextureGL() const { return m_hTextureGL; }
	// Returns the GL texture target
	GLenum GetTargetGL() const { return m_TargetGL; }

	// Resolve queued-resource indirection and return the underlying GL resource
	static FGpuTexture_OpenGL* Get(FGpuTexture* pTexture);

private:
	GLuint m_hTextureGL = 0;
	GLenum m_TargetGL = GL_TEXTURE_2D;

	FGpuContext_OpenGL* m_pContext;
	uint8* m_aInitialData[F_GPU_MAX_MIP_LEVELS] = {};
};
