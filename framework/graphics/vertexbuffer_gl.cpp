// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// File: vertexbuffer.cpp
//
// Copyright (C) Markus Buretorp
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

#include <sdk/glew/glew.h>
#include "vertexbuffer.h"

using namespace NFramework;

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Name:		CIndexBuffer
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
NFramework::CIndexBuffer::CIndexBuffer()
{
	m_hIB = 0;
	m_nIndices = 0;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Name:		~CIndexBuffer
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
NFramework::CIndexBuffer::~CIndexBuffer()
{
	Destroy();
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Name:		Create
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void NFramework::CIndexBuffer::Create(ERenderDeviceBufferType Type, int nIndices)
{
	F_ASSERT(m_hIB == 0);

	int nBytes = nIndices * 2;
	int glType = CRenderDevice::TranslateVBType(Type);

	m_nIndices = nIndices;

	glGenBuffers(1, &m_hIB);
	glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, m_hIB);
	glBufferData(GL_ELEMENT_ARRAY_BUFFER, nBytes, 0x0, glType);

	RD_CHECKERRORS();
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Name:		Destroy
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void NFramework::CIndexBuffer::Destroy()
{
	if (m_hIB)
	{
		glDeleteBuffers(1, &m_hIB);
		RD_CHECKERRORS();
		m_hIB = 0;
		m_nIndices = 0;
	}
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Name:		Lock
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
uint16* NFramework::CIndexBuffer::Lock(ERenderDeviceAccessMode Mode)
{
	int glMode = CRenderDevice::TranslateAccessMode(Mode);

	glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, m_hIB);
	uint16 *pPtr = (uint16*)glMapBuffer(GL_ELEMENT_ARRAY_BUFFER, glMode);

	RD_CHECKERRORS();

	return pPtr;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Name:		Unlock
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void NFramework::CIndexBuffer::Unlock()
{
	glUnmapBuffer(GL_ELEMENT_ARRAY_BUFFER);
}

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Name:		CVertexBuffer
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
CVertexBuffer::CVertexBuffer()
{
	m_hVB = 0;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Name:		~CVertexBuffer
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
CVertexBuffer::~CVertexBuffer()
{
	Destroy();
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Name:		Create
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void CVertexBuffer::Create(ERenderDeviceBufferType Type, int nBytes)
{
	F_ASSERT(m_hVB == 0);

	int glType = CRenderDevice::TranslateVBType(Type);

	glGenBuffers(1, &m_hVB);
	glBindBuffer(GL_ARRAY_BUFFER, m_hVB);
	glBufferData(GL_ARRAY_BUFFER, nBytes, 0x0, glType);

	RD_CHECKERRORS();
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Name:		Destroy
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void CVertexBuffer::Destroy()
{
	if (m_hVB)
	{
		glDeleteBuffers(1, &m_hVB);
		RD_CHECKERRORS();
		m_hVB = 0;
	}
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Name:		Lock
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void* CVertexBuffer::Lock(ERenderDeviceAccessMode Mode)
{
	int glMode = CRenderDevice::TranslateAccessMode(Mode);

	glBindBuffer(GL_ARRAY_BUFFER, m_hVB);
	void *pPtr = glMapBuffer(GL_ARRAY_BUFFER, glMode);

	RD_CHECKERRORS();

	return pPtr;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Name:		Unlock
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void CVertexBuffer::Unlock()
{
	glUnmapBuffer(GL_ARRAY_BUFFER);
}

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Name:		CommitAlloc
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void CVertexBufferAllocator::CommitAlloc(CVertexBuffer *pVB, ERenderDeviceBufferType Type)
{
	F_ASSERT(m_nBytes > 0);
	pVB->Create(Type, m_nBytes);
	m_nBytes = 0;
}
