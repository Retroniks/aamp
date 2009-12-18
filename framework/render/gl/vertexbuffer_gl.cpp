// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// File: vertexbuffer_gl.cpp
//
// Copyright (C) Markus Buretorp
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

#include <sdk/glew/glew.h>
//#include "gl3.h"
#include <framework/render/vertexbuffer.h>

using namespace NFramework;

//#define D_MEMORYDEBUG_GPU

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	CIndexBuffer
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
CIndexBuffer::CIndexBuffer()
{
	m_glIB = 0;
	m_Size = 0;
	m_BaseOffset = 0;
	m_bShared = false;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	CIndexBuffer
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
CIndexBuffer::CIndexBuffer(CIndexBuffer &rIB, ERenderDevicePrim Primitive, int BaseOffset, int nIndices)
{
	m_Size = nIndices;
	m_Usage = RD_USAGE_DYNAMIC;
	m_BaseOffset = BaseOffset;
	m_bShared = true;
	m_glIB = rIB.m_glIB;
	m_glPrimitive = CRenderDevice::TranslatePrimitive(Primitive);
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	~CIndexBuffer
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
CIndexBuffer::~CIndexBuffer()
{
	Destroy();
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	Create
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void CIndexBuffer::Create(ERenderDeviceUsage Usage, ERenderDevicePrim Primitive, int nIndices, const uint16 *pData)
{
	F_ASSERT(m_glIB == 0 && !m_bShared);

	int nBytes = nIndices * 2;

	m_Usage = Usage;
	m_Size = nIndices;
	m_glPrimitive = CRenderDevice::TranslatePrimitive(Primitive);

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
		uint16 *pGuard = Map(RD_MAP_WRITE) + m_Size;
		*pGuard = 0xBABE;
		glUnmapBuffer(GL_ELEMENT_ARRAY_BUFFER);
	}
#endif

	RD_CHECKERRORS();
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	Destroy
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void CIndexBuffer::Destroy()
{
	if (m_glIB && !m_bShared)
	{
		glDeleteBuffers(1, &m_glIB);
		RD_CHECKERRORS();
		m_glIB = 0;
		m_Size = 0;
	}
}

//// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
//// Function:	Map
//// Description: N/A
//// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
//uint16* CIndexBuffer::Map(ERenderDeviceMap Mode)
//{
//	F_ASSERT(m_glIB != 0 && !m_bShared);
//	F_ASSERT2(m_Usage == RD_USAGE_DYNAMIC, "Can not map a buffer with dynamic usage");
//
//	glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, m_glIB);
//	uint16 *pPtr = (uint16*)glMapBuffer(GL_ELEMENT_ARRAY_BUFFER, CRenderDevice::TranslateAccessMode(Mode));
//
//	RD_CHECKERRORS();
//
//	return pPtr;
//}
//
//// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
//// Function:	Unmap
//// Description: N/A
//// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
//void CIndexBuffer::Unmap()
//{
//	F_ASSERT(m_glIB != 0 && !m_bShared);
//	glUnmapBuffer(GL_ELEMENT_ARRAY_BUFFER);
//
//#ifdef D_MEMORYDEBUG_GPU
//	uint16 *pGuard = Map(RD_MAP_READ) + m_Size;
//	if (*pGuard != 0xBABE)
//	{
//		F_TRACEALWAYS("VERTEX BUFFER OVERRUN DETECTED. HALTING!\n");
//		F_BREAKPOINT;
//	}
//	glUnmapBuffer(GL_ELEMENT_ARRAY_BUFFER);
//#endif
//
//	RD_CHECKERRORS();
//}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	Update
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void CIndexBuffer::Update(int iFirst, int nIndices, const uint16 *pData)
{
	F_ASSERT(iFirst+nIndices <= m_Size);

	int MapOffset = m_BaseOffset + iFirst*2;
	int MapLength = nIndices*2;

	glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, m_glIB);
	//void *pPtr = glMapBufferRange(GL_ELEMENT_ARRAY_BUFFER, MapOffset, MapLength, GL_MAP_WRITE_BIT | GL_MAP_INVALIDATE_RANGE_BIT);
	//MemCopy(pPtr, pData, MapLength);
	//glUnmapBuffer(GL_ELEMENT_ARRAY_BUFFER);

	glBufferSubData(GL_ELEMENT_ARRAY_BUFFER, MapOffset, MapLength, 0x0);
	glBufferSubData(GL_ELEMENT_ARRAY_BUFFER, MapOffset, MapLength, pData);

	RD_CHECKERRORS();
}

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	CVertexBuffer
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
CVertexBuffer::CVertexBuffer()
{
	m_glVB = 0;
	m_Size = 0;
	m_BaseOffset = 0;
	m_bShared = false;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	CVertexBuffer
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
NFramework::CVertexBuffer::CVertexBuffer(CVertexBuffer &rVB, int BaseOffset, int nBytes)
{
	m_glVB = rVB.m_glVB;
	m_Size = nBytes;
	m_Usage = RD_USAGE_DYNAMIC;
	m_BaseOffset = BaseOffset;
	m_bShared = true;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	~CVertexBuffer
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
CVertexBuffer::~CVertexBuffer()
{
	Destroy();
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	Create
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void CVertexBuffer::Create(ERenderDeviceUsage Usage, int nBytes, const void *pData)
{
	F_ASSERT(m_glVB == 0 && !m_bShared);

	m_Usage = Usage;
	m_Size = nBytes;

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
		uint16 *pGuard = (uint16*)((uint8*)Map(RD_MAP_WRITE) + m_Size);
		*pGuard = 0xBABE;
		glUnmapBuffer(GL_ARRAY_BUFFER);
	}
#endif

	RD_CHECKERRORS();
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	Destroy
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void CVertexBuffer::Destroy()
{
	if (m_glVB && !m_bShared)
	{
		glDeleteBuffers(1, &m_glVB);
		RD_CHECKERRORS();
		m_glVB = 0;
		m_Size = 0;
	}
}

//// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
//// Function:	Map
//// Description: N/A
//// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
//void* CVertexBuffer::Map(ERenderDeviceMap Mode)
//{
//	F_ASSERT(m_glVB != 0);
//	F_ASSERT2(m_Usage == RD_USAGE_DYNAMIC, "Can not map a buffer with dynamic usage");
//
//	glBindBuffer(GL_ARRAY_BUFFER, m_glVB);
//	void *pPtr = glMapBufferRange(GL_ARRAY_BUFFER, m_BaseOffset, m_Size, CRenderDevice::TranslateAccessMode(Mode));
//
//	RD_CHECKERRORS();
//
//	return pPtr;
//}
//
//// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
//// Function:	Unmap
//// Description: N/A
//// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
//void CVertexBuffer::Unmap()
//{
//	F_ASSERT(m_glVB != 0);
//
//	glUnmapBuffer(GL_ARRAY_BUFFER);
//
//#ifdef D_MEMORYDEBUG_GPU
//	uint16 *pGuard = (uint16*)((uint8*)Map(RD_MAP_READ) + m_Size);
//	if (*pGuard != 0xBABE)
//	{
//		F_TRACEALWAYS("VERTEX BUFFER OVERRUN DETECTED. HALTING!\n");
//		F_BREAKPOINT;
//	}
//	glUnmapBuffer(GL_ARRAY_BUFFER);
//#endif
//
//	RD_CHECKERRORS();
//}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	Update
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void CVertexBuffer::Update(int Offset, int nBytes, const void *pData)
{
	F_ASSERT(Offset+nBytes <= m_Size);

	int MapOffset = m_BaseOffset + Offset;
	int MapLength = nBytes;

	glBindBuffer(GL_ARRAY_BUFFER, m_glVB);
	//void *pPtr = glMapBufferRange(GL_ARRAY_BUFFER, MapOffset, MapLength, GL_MAP_WRITE_BIT | GL_MAP_INVALIDATE_RANGE_BIT);
	//MemCopy(pPtr, pData, nBytes);
	//glUnmapBuffer(GL_ARRAY_BUFFER);

	glBufferSubData(GL_ARRAY_BUFFER, MapOffset, MapLength, 0x0);
	glBufferSubData(GL_ARRAY_BUFFER, MapOffset, MapLength, pData);

	RD_CHECKERRORS();
}

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	CUniformBuffer
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
NFramework::CUniformBuffer::CUniformBuffer()
{
	m_glUB = 0;
	m_Size = 0;
	m_BaseOffset = 0;
	m_bShared = false;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	CUniformBuffer
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
NFramework::CUniformBuffer::CUniformBuffer(CUniformBuffer &rUB, int BaseOffset, int nBytes)
{
	m_glUB = rUB.m_glUB;
	m_Size = nBytes;
	m_Usage = RD_USAGE_DYNAMIC;
	m_BaseOffset = BaseOffset;
	m_bShared = true;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	~CUniformBuffer
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
NFramework::CUniformBuffer::~CUniformBuffer()
{
	Destroy();
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	Create
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void NFramework::CUniformBuffer::Create(ERenderDeviceUsage Usage, int nBytes, const void *pData)
{
	F_ASSERT(m_glUB == 0 && !m_bShared);

	m_Usage = Usage;
	m_Size = nBytes;

	glGenBuffers(1, &m_glUB);
	glBindBuffer(GL_UNIFORM_BUFFER, m_glUB);
	glBufferData(GL_UNIFORM_BUFFER, nBytes, pData, CRenderDevice::TranslateUsage(Usage));

	RD_CHECKERRORS();
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	Destroy
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void NFramework::CUniformBuffer::Destroy()
{
	if (m_glUB && !m_bShared)
	{
		glDeleteBuffers(1, &m_glUB);
		RD_CHECKERRORS();
		m_glUB = 0;
		m_Size = 0;
	}
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	Update
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void NFramework::CUniformBuffer::Update(int Offset, int nBytes, const void *pData)
{
	F_ASSERT(Offset+nBytes <= m_Size);

	int MapOffset = m_BaseOffset + Offset;
	int MapLength = nBytes;

	glBindBuffer(GL_UNIFORM_BUFFER, m_glUB);
	glBufferSubData(GL_UNIFORM_BUFFER, MapOffset, MapLength, 0x0);
	glBufferSubData(GL_UNIFORM_BUFFER, MapOffset, MapLength, pData);

	RD_CHECKERRORS();
}

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	CRenderBufferHeap
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
CRenderBufferHeap::CRenderBufferHeap(int MaxBuffers, int VBSize, int IBSize, int UBSize) : 
	m_nIB(0), m_nVB(0), m_nUB(0), m_IBOffset(0), m_VBOffset(0), m_UBOffset(0), m_iBuffer(0), m_MaxBuffers(MaxBuffers), m_Alignment(32)
{
	glGetIntegerv(GL_UNIFORM_BUFFER_OFFSET_ALIGNMENT, &m_Alignment);
	m_Alignment = Max(m_Alignment-1, 32-1);

	m_IB[0].Create(RD_USAGE_DYNAMIC, RD_PRIM_TRIANGLE, IBSize, 0x0);
	m_IB[1].Create(RD_USAGE_DYNAMIC, RD_PRIM_TRIANGLE, IBSize, 0x0);

	m_VB[0].Create(RD_USAGE_DYNAMIC, VBSize, 0x0);
	m_VB[1].Create(RD_USAGE_DYNAMIC, VBSize, 0x0);

	m_UB[0].Create(RD_USAGE_DYNAMIC, UBSize, 0x0);
	m_UB[1].Create(RD_USAGE_DYNAMIC, UBSize, 0x0);

	m_pIBPool = (CIndexBuffer*)new int8 [MaxBuffers * sizeof(CIndexBuffer)];
	m_pVBPool = (CVertexBuffer*)new int8 [MaxBuffers * sizeof(CVertexBuffer)];
	m_pUBPool = (CUniformBuffer*)new int8 [MaxBuffers * sizeof(CUniformBuffer)];
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	~CRenderBufferHeap
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
CRenderBufferHeap::~CRenderBufferHeap()
{
	delete (int8*)m_pIBPool;
	delete (int8*)m_pVBPool;
	delete (int8*)m_pUBPool;

	m_IB[0].Destroy();
	m_IB[1].Destroy();
	m_VB[0].Destroy();
	m_VB[1].Destroy();
	m_UB[0].Destroy();
	m_UB[1].Destroy();
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	Clear
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void CRenderBufferHeap::Clear()
{
	m_nIB = 0;
	m_nVB = 0;
	m_nUB = 0;
	m_IBOffset = 0;
	m_VBOffset = 0;
	m_UBOffset = 0;
	m_iBuffer ^= 1;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	AllocIndexBuffer
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
CIndexBuffer* NFramework::CRenderBufferHeap::AllocIndexBuffer(ERenderDevicePrim Prim, int nIndices)
{
	int nBytes = nIndices*2;
	int Size = nBytes + m_Alignment;
	int Offset = m_IBOffset;
	int OffsetAligned = (Offset + m_Alignment) & ~m_Alignment;

	F_ASSERT2(Offset+Size < m_IB[m_iBuffer].GetSize()*2 && m_nIB+1 < m_MaxBuffers, "Out of VBM memory");

	m_IBOffset += Size;

	CIndexBuffer *pIB = m_pIBPool + m_nIB++;

#ifdef D_MEMORYDEBUG
#undef new
	new (pIB) CIndexBuffer(m_IB[m_iBuffer], Prim, OffsetAligned, nIndices);
#define new new(__FILE__, __LINE__)
#else
	new (pIB) CIndexBuffer(m_IB[m_iBuffer], Prim, OffsetAligned, nIndices);
#endif

	return pIB;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	AllocVertexBuffer
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
CVertexBuffer* NFramework::CRenderBufferHeap::AllocVertexBuffer(int nBytes)
{
	int Size = nBytes + m_Alignment;
	int Offset = m_VBOffset;
	int OffsetAligned = (Offset + m_Alignment) & ~m_Alignment;

	F_ASSERT2(Offset+Size < m_VB[m_iBuffer].GetSize() && m_nVB+1 < m_MaxBuffers, "Out of VBM memory");

	m_VBOffset += Size;

	CVertexBuffer *pVB = m_pVBPool + m_nVB++;

#ifdef D_MEMORYDEBUG
#undef new
	new (pVB) CVertexBuffer(m_VB[m_iBuffer], OffsetAligned, nBytes);
#define new new(__FILE__, __LINE__)
#else
	new (pVB) CVertexBuffer(m_VB[m_iBuffer], OffsetAligned, nBytes);
#endif

	return pVB;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	AllocUniformBuffer
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
CUniformBuffer* NFramework::CRenderBufferHeap::AllocUniformBuffer(int nBytes)
{
	int Size = nBytes + m_Alignment;
	int Offset = m_UBOffset;
	int OffsetAligned = (Offset + m_Alignment) & ~m_Alignment;

	F_ASSERT2(Offset+Size < m_UB[m_iBuffer].GetSize() && m_nUB+1 < m_MaxBuffers, "Out of VBM memory");

	m_UBOffset += Size;

	CUniformBuffer *pUB = m_pUBPool + m_nUB++;

#ifdef D_MEMORYDEBUG
#undef new
	new (pUB) CUniformBuffer(m_UB[m_iBuffer], OffsetAligned, nBytes);
#define new new(__FILE__, __LINE__)
#else
	new (pUB) CUniformBuffer(m_UB[m_iBuffer], OffsetAligned, nBytes);
#endif

	return pUB;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	AllocUniformBuffer
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
CUniformBuffer* NFramework::CRenderBufferHeap::AllocUniformBuffer(int nMat4, int nVec4, int nVec3, int nVec2, int nFloat)
{
	return AllocUniformBuffer(64*nMat4 + 16*nVec4 + 16*nVec3 + 16*nVec2 + 4*nFloat);
}
