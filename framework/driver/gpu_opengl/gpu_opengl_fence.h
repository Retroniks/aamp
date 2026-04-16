// ----------------------------------------------------------------
// File: gpu_opengl_fence.h
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#pragma once

#include <framework/graphics/gpu/gpu_fence.h>

// ----------------------------------------------------------------
// Class:		FGpuFence_OpenGL
// Description:	OpenGL fence wrapping GLsync
// ----------------------------------------------------------------
class FGpuFence_OpenGL : public FGpuFence
{
public:
	FGpuFence_OpenGL(GLsync Sync);
	~FGpuFence_OpenGL();

	// Returns true if the GPU has signalled this fence (work is complete)
	virtual bool Query() const override final;
	// Block the calling thread until the GPU signals this fence
	virtual void Wait() override final;
	// Release the fence resource
	virtual void Destroy() override final;

private:
	GLsync m_Sync;
};
