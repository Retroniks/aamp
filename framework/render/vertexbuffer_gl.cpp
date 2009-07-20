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
	m_glIB = 0;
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
void NFramework::CIndexBuffer::Create(ERenderDeviceBufferType Type, ERenderDevicePrim Primitive, int nIndices)
{
	F_ASSERT(m_glIB == 0);

	int nBytes = nIndices * 2;
	
	m_nIndices = nIndices;
	m_Primitive = CRenderDevice::TranslatePrimitive(Primitive);

#ifdef D_MEMORYDEBUG
	nBytes += 2;
#endif

	glGenBuffers(1, &m_glIB);
	glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, m_glIB);
	glBufferData(GL_ELEMENT_ARRAY_BUFFER, nBytes, 0x0, CRenderDevice::TranslateVBType(Type));

#ifdef D_MEMORYDEBUG
	uint16 *pGuard = Lock(RD_ACCESSMODE_WRITE) + m_nIndices;
	*pGuard = 0xBABE;
	glUnmapBuffer(GL_ELEMENT_ARRAY_BUFFER);
#endif

	RD_CHECKERRORS();
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Name:		Destroy
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void NFramework::CIndexBuffer::Destroy()
{
	if (m_glIB)
	{
		glDeleteBuffers(1, &m_glIB);
		RD_CHECKERRORS();
		m_glIB = 0;
		m_nIndices = 0;
	}
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Name:		Lock
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
uint16* NFramework::CIndexBuffer::Lock(ERenderDeviceAccessMode Mode)
{
	F_ASSERT(m_glIB != 0);

	glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, m_glIB);
	uint16 *pPtr = (uint16*)glMapBuffer(GL_ELEMENT_ARRAY_BUFFER, CRenderDevice::TranslateAccessMode(Mode));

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

#ifdef D_MEMORYDEBUG
	uint16 *pGuard = Lock(RD_ACCESSMODE_READ) + m_nIndices;
	if (*pGuard != 0xBABE)
	{
		F_TRACEALWAYS("VERTEX BUFFER OVERRUN DETECTED. HALTING!\n");
		F_BREAKPOINT();
	}
	glUnmapBuffer(GL_ELEMENT_ARRAY_BUFFER);
#endif

	RD_CHECKERRORS();
}

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Name:		CVertexBuffer
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
CVertexBuffer::CVertexBuffer()
{
	m_glVB = 0;
	m_nBytes = 0;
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
	F_ASSERT(m_glVB == 0);

	m_nBytes = nBytes;

#ifdef D_MEMORYDEBUG
	nBytes += 2;
#endif

	glGenBuffers(1, &m_glVB);
	glBindBuffer(GL_ARRAY_BUFFER, m_glVB);
	glBufferData(GL_ARRAY_BUFFER, nBytes, 0x0, CRenderDevice::TranslateVBType(Type));

#ifdef D_MEMORYDEBUG
	uint16 *pGuard = (uint16*)((uint8*)Lock(RD_ACCESSMODE_WRITE) + m_nBytes);
	*pGuard = 0xBABE;
	glUnmapBuffer(GL_ARRAY_BUFFER);
#endif

	RD_CHECKERRORS();
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Name:		Destroy
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void CVertexBuffer::Destroy()
{
	if (m_glVB)
	{
		glDeleteBuffers(1, &m_glVB);
		RD_CHECKERRORS();
		m_glVB = 0;
		m_nBytes = 0;
	}
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Name:		Lock
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void* CVertexBuffer::Lock(ERenderDeviceAccessMode Mode)
{
	F_ASSERT(m_glVB != 0);

	glBindBuffer(GL_ARRAY_BUFFER, m_glVB);
	void *pPtr = glMapBuffer(GL_ARRAY_BUFFER, CRenderDevice::TranslateAccessMode(Mode));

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

#ifdef D_MEMORYDEBUG
	uint16 *pGuard = (uint16*)((uint8*)Lock(RD_ACCESSMODE_READ) + m_nBytes);
	if (*pGuard != 0xBABE)
	{
		F_TRACEALWAYS("VERTEX BUFFER OVERRUN DETECTED. HALTING!\n");
		F_BREAKPOINT();
	}
	glUnmapBuffer(GL_ARRAY_BUFFER);
#endif

	RD_CHECKERRORS();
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
