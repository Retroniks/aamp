// ----------------------------------------------------------------
// File: gpu_opengl_fence.cpp
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#include <glad/gl.h>
#include "gpu_opengl_fence.h"

// ----------------------------------------------------------------
// Function:	FGpuFence_OpenGL
// Description:	N/A
// ----------------------------------------------------------------
FGpuFence_OpenGL::FGpuFence_OpenGL(GLsync Sync)
	: m_Sync(Sync)
{
}

// ----------------------------------------------------------------
// Function:	~FGpuFence_OpenGL
// Description:	N/A
// ----------------------------------------------------------------
FGpuFence_OpenGL::~FGpuFence_OpenGL()
{
	Destroy();
}

// ----------------------------------------------------------------
// Function:	Query
// Description:	Returns true if the GPU has completed past this sync point
// ----------------------------------------------------------------
bool FGpuFence_OpenGL::Query() const
{
	if (!m_Sync)
		return true;

	GLint Status = GL_UNSIGNALED;
	GLsizei Length = 0;
	glGetSynciv(m_Sync, GL_SYNC_STATUS, sizeof(Status), &Length, &Status);
	return Status == GL_SIGNALED;
}

// ----------------------------------------------------------------
// Function:	Wait
// Description:	Block until the GPU signals past this sync point
// ----------------------------------------------------------------
void FGpuFence_OpenGL::Wait()
{
	if (m_Sync)
	{
		glClientWaitSync(m_Sync, GL_SYNC_FLUSH_COMMANDS_BIT, GL_TIMEOUT_IGNORED);
	}
}

// ----------------------------------------------------------------
// Function:	Destroy
// Description:	Release the GL sync object
// ----------------------------------------------------------------
void FGpuFence_OpenGL::Destroy()
{
	if (m_Sync)
	{
		glDeleteSync(m_Sync);
		m_Sync = nullptr;
	}
}
