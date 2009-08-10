// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// File: vertexbuffer.cpp
//
// Copyright (C) Markus Buretorp
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

#include <sdk/glew/glew.h>
#include "vertexbuffer.h"

using namespace NFramework;

//#define D_MEMORYDEBUG_GPU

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
void NFramework::CIndexBuffer::Create(ERenderDeviceUsage Usage, ERenderDevicePrim Primitive, int nIndices, const uint16 *pData)
{
	F_ASSERT(m_glIB == 0);

	int nBytes = nIndices * 2;

	m_Usage = Usage;
	m_nIndices = nIndices;
	m_Primitive = CRenderDevice::TranslatePrimitive(Primitive);

#ifdef D_MEMORYDEBUG_GPU
	if (Usage == RD_USAGE_DYNAMIC)
		nBytes += 2;
#endif

	glGenBuffers(1, &m_glIB);
	glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, m_glIB);
	glBufferData(GL_ELEMENT_ARRAY_BUFFER, nBytes, pData, CRenderDevice::TranslateUsage(Usage));

#ifdef D_MEMORYDEBUG_GPU
	if (Usage == RD_USAGE_DYNAMIC)
	{
		uint16 *pGuard = Map(RD_MAP_WRITE) + m_nIndices;
		*pGuard = 0xBABE;
		glUnmapBuffer(GL_ELEMENT_ARRAY_BUFFER);
	}
#endif

//	F_TRACE("OpenGL backend: Allocating index buffer\n");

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
// Name:		Map
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
uint16* NFramework::CIndexBuffer::Map(ERenderDeviceMap Mode)
{
	F_ASSERT(m_glIB != 0);
	F_ASSERT2(m_Usage == RD_USAGE_DYNAMIC, "Can not map a buffer with dynamic usage");

	glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, m_glIB);
	uint16 *pPtr = (uint16*)glMapBuffer(GL_ELEMENT_ARRAY_BUFFER, CRenderDevice::TranslateAccessMode(Mode));

	RD_CHECKERRORS();

	return pPtr;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Name:		Unmap
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void NFramework::CIndexBuffer::Unmap()
{
	glUnmapBuffer(GL_ELEMENT_ARRAY_BUFFER);

#ifdef D_MEMORYDEBUG_GPU
	uint16 *pGuard = Map(RD_MAP_READ) + m_nIndices;
	if (*pGuard != 0xBABE)
	{
		F_TRACEALWAYS("VERTEX BUFFER OVERRUN DETECTED. HALTING!\n");
		F_BREAKPOINT();
	}
	glUnmapBuffer(GL_ELEMENT_ARRAY_BUFFER);
#endif

	RD_CHECKERRORS();
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Name:		Update
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void CIndexBuffer::Update(int Offset, int nIndices, const void *pData)
{
	F_ASSERT(Offset+nIndices <= m_nIndices);

	glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, m_glIB);
	glBufferSubData(GL_ELEMENT_ARRAY_BUFFER, Offset*2, nIndices*2, pData);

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
void CVertexBuffer::Create(ERenderDeviceUsage Usage, int nBytes, const void *pData)
{
	F_ASSERT(m_glVB == 0);

	m_Usage = Usage;
	m_nBytes = nBytes;

#ifdef D_MEMORYDEBUG_GPU
	if (Usage == RD_USAGE_DYNAMIC)
		nBytes += 2;
#endif

	glGenBuffers(1, &m_glVB);
	glBindBuffer(GL_ARRAY_BUFFER, m_glVB);
	glBufferData(GL_ARRAY_BUFFER, nBytes, pData, CRenderDevice::TranslateUsage(Usage));

#ifdef D_MEMORYDEBUG_GPU
	if (Usage == RD_USAGE_DYNAMIC)
	{
		uint16 *pGuard = (uint16*)((uint8*)Map(RD_MAP_WRITE) + m_nBytes);
		*pGuard = 0xBABE;
		glUnmapBuffer(GL_ARRAY_BUFFER);
	}
#endif

//	F_TRACE("OpenGL backend: Allocating vertex buffer\n");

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
// Name:		Map
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void* CVertexBuffer::Map(ERenderDeviceMap Mode)
{
	F_ASSERT(m_glVB != 0);
	F_ASSERT2(m_Usage == RD_USAGE_DYNAMIC, "Can not map a buffer with dynamic usage");

	glBindBuffer(GL_ARRAY_BUFFER, m_glVB);
	void *pPtr = glMapBuffer(GL_ARRAY_BUFFER, CRenderDevice::TranslateAccessMode(Mode));

	RD_CHECKERRORS();

	return pPtr;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Name:		Unmap
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void CVertexBuffer::Unmap()
{
	glUnmapBuffer(GL_ARRAY_BUFFER);

#ifdef D_MEMORYDEBUG_GPU
	uint16 *pGuard = (uint16*)((uint8*)Map(RD_MAP_READ) + m_nBytes);
	if (*pGuard != 0xBABE)
	{
		F_TRACEALWAYS("VERTEX BUFFER OVERRUN DETECTED. HALTING!\n");
		F_BREAKPOINT();
	}
	glUnmapBuffer(GL_ARRAY_BUFFER);
#endif

	RD_CHECKERRORS();
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Name:		Update
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void CVertexBuffer::Update(int Offset, int nBytes, const void *pData)
{
	F_ASSERT(Offset+nBytes<= m_nBytes);

	glBindBuffer(GL_ARRAY_BUFFER, m_glVB);
	glBufferSubData(GL_ARRAY_BUFFER, Offset, nBytes, pData);

	RD_CHECKERRORS();
}

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Name:		CommitAlloc
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void CVertexBufferAllocator::CommitAlloc(CVertexBuffer *pVB, ERenderDeviceUsage Usage)
{
	F_ASSERT(m_nBytes > 0);
	pVB->Create(Usage, m_nBytes, 0x0);
	m_nBytes = 0;
}
