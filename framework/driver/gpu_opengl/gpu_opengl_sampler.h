// ----------------------------------------------------------------
// File: gpu_opengl_sampler.h
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#pragma once

#include <glad/gl.h>
#include <framework/graphics/gpu/gpu_sampler.h>

class FGpuContext_OpenGL;

// ----------------------------------------------------------------
// Class:		FGpuSampler_OpenGL
// Description:	N/A
// ----------------------------------------------------------------
class FGpuSampler_OpenGL : public FGpuSampler
{
public:
	FGpuSampler_OpenGL(FGpuContext_OpenGL* pContext, const FGpuSamplerDesc& Desc);
	virtual ~FGpuSampler_OpenGL();

	// Enqueue for deletion
	virtual void Release() override final;

	// Create the GL sampler object (must be called on the GL thread)
	void Realize();
	// Returns the GL sampler handle
	GLuint GetSamplerGL() const { return m_hSamplerGL; }

private:
	FGpuSamplerDesc m_Desc;
	FGpuContext_OpenGL* m_pContext;
	GLuint m_hSamplerGL = 0;
};
