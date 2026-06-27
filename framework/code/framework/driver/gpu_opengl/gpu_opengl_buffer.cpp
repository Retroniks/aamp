// ----------------------------------------------------------------
// File: gpu_opengl_buffer.cpp
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#include <glad/gl.h>
#include <framework/base/memory/memory.h>
#include "gpu_opengl_buffer.h"
#include "gpu_opengl_context.h"
#include "gpu_opengl_translation.h"

// ----------------------------------------------------------------
// Function:	FGpuBuffer_OpenGL
// Description:	N/A
// ----------------------------------------------------------------
FGpuBuffer_OpenGL::FGpuBuffer_OpenGL(FGpuContext_OpenGL* pContext, const FGpuBufferDesc& Desc) : m_pContext(pContext)
{
	m_Usage = Desc.m_Usage;
	m_Hint = Desc.m_Hint;
	m_Size = Desc.m_Size;

	m_TargetGL = FGpuTranslation_OpenGL::ToBufferTarget(Desc.m_Usage);

	if (Desc.m_pData && Desc.m_Size > 0)
	{
		if (Desc.m_bFreeData)
			m_pInitialData = const_cast<uint8*>(static_cast<const uint8*>(Desc.m_pData));
		else
		{
			m_pInitialData = new uint8 [Desc.m_Size];
			FMemory::Copy(m_pInitialData, Desc.m_pData, Desc.m_Size);
		}
	}
}

// ----------------------------------------------------------------
// Function:	~FGpuBuffer_OpenGL
// Description:	N/A
// ----------------------------------------------------------------
FGpuBuffer_OpenGL::~FGpuBuffer_OpenGL()
{
	if (m_hBufferGL)
	{
		glDeleteBuffers(1, &m_hBufferGL);
		m_hBufferGL = 0;
	}

	delete[] m_pInitialData;
	m_pInitialData = nullptr;
}

// ----------------------------------------------------------------
// Function:	Release
// Description:	N/A
// ----------------------------------------------------------------
void FGpuBuffer_OpenGL::Release()
{
	m_pContext->Delete(this);
}

// ----------------------------------------------------------------
// Function:	Realize
// Description:	Create GL buffer object and upload initial data (must be on GL thread)
// ----------------------------------------------------------------
void FGpuBuffer_OpenGL::Realize()
{
	if (m_hBufferGL)
		return;

	const GLenum UsageGL = FGpuTranslation_OpenGL::ToUsage(m_Hint);

	glGenBuffers(1, &m_hBufferGL);
	glBindBuffer(m_TargetGL, m_hBufferGL);
	glBufferData(m_TargetGL, m_Size, m_pInitialData, UsageGL);

	delete[] m_pInitialData;
	m_pInitialData = nullptr;
}

// ----------------------------------------------------------------
// Function:	Update
// Description:	Write new data into a sub-range of the buffer
// ----------------------------------------------------------------
void FGpuBuffer_OpenGL::Update(const void* pData, size_t ByteOffset, size_t ByteWidth)
{
	Realize();

	glBindBuffer(m_TargetGL, m_hBufferGL);
	glBufferSubData(m_TargetGL, ByteOffset, ByteWidth, pData);
}

// ----------------------------------------------------------------
// Function:	Orphan
// Description:	Orphan and reallocate the buffer to avoid GPU stall
// ----------------------------------------------------------------
void FGpuBuffer_OpenGL::Orphan()
{
	Realize();

	const GLenum UsageGL = FGpuTranslation_OpenGL::ToUsage(m_Hint);

	glBindBuffer(m_TargetGL, m_hBufferGL);
	glBufferData(m_TargetGL, m_Size, nullptr, UsageGL);
}

// ----------------------------------------------------------------
// Function:	Get
// Description:	N/A
// ----------------------------------------------------------------
FGpuBuffer_OpenGL* FGpuBuffer_OpenGL::Get(FGpuBuffer* pBuffer, size_t& rByteOffset)
{
	FGpuBuffer* pResolved = ResolveBuffer(pBuffer, rByteOffset);
	return static_cast<FGpuBuffer_OpenGL*>(pResolved);
}

// ----------------------------------------------------------------
// Function:	Get
// Description:	N/A
// ----------------------------------------------------------------
FGpuBuffer_OpenGL* FGpuBuffer_OpenGL::Get(FGpuBuffer* pBuffer)
{
	size_t ByteOffset = 0;
	return Get(pBuffer, ByteOffset);
}

//////////////////////////////////////////////////////////////////////////

// ----------------------------------------------------------------
// Function:	FGpuTransferBuffer_OpenGL
// Description:	N/A
// ----------------------------------------------------------------
FGpuTransferBuffer_OpenGL::FGpuTransferBuffer_OpenGL(const FGpuTransferBufferDesc& Desc)
{
	m_Usage = Desc.m_Usage;
	m_Size = Desc.m_Size;
	m_pData = new uint8[Desc.m_Size];
}

// ----------------------------------------------------------------
// Function:	~FGpuTransferBuffer_OpenGL
// Description:	N/A
// ----------------------------------------------------------------
FGpuTransferBuffer_OpenGL::~FGpuTransferBuffer_OpenGL()
{
	delete[] m_pData;
	m_pData = nullptr;
}

// ----------------------------------------------------------------
// Function:	Map
// Description:	N/A
// ----------------------------------------------------------------
void* FGpuTransferBuffer_OpenGL::Map(bool /*bCycle*/)
{
	return m_pData;
}

// ----------------------------------------------------------------
// Function:	Unmap
// Description:	N/A
// ----------------------------------------------------------------
void FGpuTransferBuffer_OpenGL::Unmap()
{
}
