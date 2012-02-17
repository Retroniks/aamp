// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// File: renderdrv_geometry.cpp
//
// Copyright (C) Markus Buretorp
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

#include <framework/base/sys/atomic.h>
#include "renderdrv.h"

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	FRenderBuffer
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
FRenderBuffer::FRenderBuffer()
{
	m_Flags = 0;
	m_pSuperSet = 0x0;
	m_pResource = 0x0;
	m_ByteWidth = 0;
	m_ByteOffset = 0;
	m_BufferData.m_pSysMem = 0x0;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	~FRenderBuffer
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
FRenderBuffer::~FRenderBuffer()
{
	Destroy();
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	Create
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void FRenderBuffer::Create(FRenderBufferType BufferType, ERenderDriverUsage Usage, int Flags, int ByteWidth, void* pData)
{
	Destroy();

	m_Type = BufferType;
	m_Flags = Flags;
	m_Usage = Usage;
	m_ByteWidth = ByteWidth;
	m_ByteOffset = 0;

	if (pData)
		Update(pData, m_ByteOffset, m_ByteWidth);
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	Create
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void FRenderBuffer::Create(FRenderBuffer* pSharedBuffer, int ByteOffset, int ByteWidth)
{
	F_ASSERT(pSharedBuffer->m_ByteWidth > 0);

	Destroy();

	m_Type = pSharedBuffer->m_Type;
	m_Flags = pSharedBuffer->m_Flags;
	m_Usage = pSharedBuffer->m_Usage;
	m_pSuperSet = pSharedBuffer;
	m_ByteWidth = ByteWidth;
	m_ByteOffset = ByteOffset;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	Destroy
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void FRenderBuffer::Destroy()
{
	if (m_Flags & F_RENDER_BUFFER_FLAG_FREESYSMEM)
		FDelete [] FAtomicExchange(m_BufferData.m_pSysMem, 0x0);

	if (m_pResource)
		m_pResource->OnDestroy();

	m_pSuperSet = 0x0;
	m_pResource = 0x0;
	m_ByteWidth = 0;
	m_ByteOffset = 0;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	Update
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void FRenderBuffer::Update(void* pData, int ByteOffset, int ByteWidth)
{
	if (ByteWidth < 0)
		ByteWidth = m_ByteWidth;

	F_ASSERT2(ByteOffset >= 0 && ByteOffset+ByteWidth <= m_ByteWidth, "Out of bounds");

	m_BufferData.m_ByteWidth = ByteWidth;
	m_BufferData.m_ByteOffset = ByteOffset;

	FAtomicExchange(m_BufferData.m_pSysMem, pData);
}

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	FRenderGeometry
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
FRenderGeometry::FRenderGeometry()
{
	m_pIB = 0x0;
	m_pVB = 0x0;
	m_Flags = 0;
	m_Stride = 0;
	FMemZero(m_VertexAttribs, sizeof(m_VertexAttribs));
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	~FRenderGeometry
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
FRenderGeometry::~FRenderGeometry()
{
	if (m_Flags & F_RENDER_GEOMETRY_FLAG_FREEBUFFERS)
	{
		FDelete m_pIB;
		FDelete m_pVB;
	}
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	Create
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void FRenderGeometry::Create(FRenderPrimitive Primitive, int Flags, FRenderBuffer* pVB, int Stride, int iFirst, int nCount)
{
	F_ASSERT(pVB->m_Type == F_RENDER_BUFFER_VERTEX);

	m_Primitive = Primitive;
	m_iFirst = iFirst;
	m_nCount = nCount;
	m_Stride = Stride;
	m_Flags = Flags;
	m_pIB = 0x0;
	m_pVB = pVB;

	FMemZero(m_VertexAttribs, sizeof(m_VertexAttribs));
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	Create
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void FRenderGeometry::Create(FRenderPrimitive Primitive, int Flags, FRenderBuffer* pVB, FRenderBuffer* pIB, int Stride, int iFirst, int nCount)
{
	F_ASSERT(pIB->m_Type == F_RENDER_BUFFER_INDEX);
	F_ASSERT(pVB->m_Type == F_RENDER_BUFFER_VERTEX);

	m_Primitive = Primitive;
	m_iFirst = iFirst;
	m_nCount = nCount;
	m_Stride = Stride;
	m_Flags = Flags;
	m_pIB = pIB;
	m_pVB = pVB;

	FMemZero(m_VertexAttribs, sizeof(m_VertexAttribs));
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	DeclareVertexAttrib
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void FRenderGeometry::DeclareVertexAttrib(ERenderDriverVertexAttrib iAttrib, int ByteOffset, int nComponents, ERenderDriverDataType Type)
{
	F_ASSERT2(ByteOffset < (1<<24), "Byte offset to large");

	uint32 Attrib = 0;
	Attrib |= uint32(ByteOffset);
	Attrib |= uint32(nComponents) << 24;
	Attrib |= uint32(Type) << 28;

	m_VertexAttribs[iAttrib] = Attrib;
}
