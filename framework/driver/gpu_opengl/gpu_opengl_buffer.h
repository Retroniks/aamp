// ----------------------------------------------------------------
// File: gpu_opengl_buffer.h
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#pragma once

#include <framework/graphics/gpu/gpu_buffer.h>

class FGpuContext_OpenGL;

// ----------------------------------------------------------------
// Class:		FGpuBuffer_OpenGL
// Description:	N/A
// ----------------------------------------------------------------
class FGpuBuffer_OpenGL : public FGpuBuffer
{
public:
	FGpuBuffer_OpenGL(FGpuContext_OpenGL* pContext, const FGpuBufferDesc& Desc);
	virtual ~FGpuBuffer_OpenGL();

	// Enqueue for deletion
	virtual void Release() override final;

	// Create the GL buffer object and upload initial data (must be called on the GL thread)
	void Realize();
	// Write new data into a sub-range of the buffer
	void Update(const void* pData, size_t ByteOffset, size_t ByteWidth);
	// Orphan and reallocate the buffer (avoids stalling when GPU still references it)
	void Orphan();

	// Returns the GL buffer target (GL_ARRAY_BUFFER, etc.)
	GLuint GetTargetGL() const { return m_TargetGL; }
	// Returns the GL buffer handle, realizing the buffer if needed
	GLuint GetBufferGL() { Realize(); return m_hBufferGL; }

	// Resolve reference-buffer indirection and return the underlying GL resource
	static FGpuBuffer_OpenGL* Get(FGpuBuffer* pBuffer, size_t& rByteOffset);
	// Resolve reference-buffer indirection and return the underlying GL resource
	static FGpuBuffer_OpenGL* Get(FGpuBuffer* pBuffer);

private:
	GLuint m_TargetGL = 0;
	GLuint m_hBufferGL = 0;
	uint8* m_pInitialData = nullptr;
	FGpuContext_OpenGL* m_pContext;
};

// ----------------------------------------------------------------
// Class:		FGpuTransferBuffer_OpenGL
// Description:	N/A
// ----------------------------------------------------------------
class FGpuTransferBuffer_OpenGL : public FGpuTransferBuffer
{
public:
	FGpuTransferBuffer_OpenGL(const FGpuTransferBufferDesc& Desc);
	virtual ~FGpuTransferBuffer_OpenGL();

	// Map transfer buffer to CPU accessible memory
	virtual void* Map(bool bCycle) override final;
	// Unmap transfer buffer from CPU accessible memory
	virtual void Unmap() override final;

	// Returns a pointer to the CPU-side staging data
	uint8* GetData() const { return m_pData; }

private:
	uint8* m_pData = nullptr;
};
