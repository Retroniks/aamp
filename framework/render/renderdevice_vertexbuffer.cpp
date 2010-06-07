// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// File: renderdevice_vertexbuffer.cpp
//
// Copyright (C) Markus Buretorp
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

#include "renderdevice.h"

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	FRenderBuffer
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
FRenderBuffer::FRenderBuffer()
{
	m_Flags = 0;
	m_pData = 0x0;
	m_pShare = 0x0;
	m_pResource = 0x0;
	m_ByteWidth = 0;
	m_ByteOffset = 0;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	~FRenderBuffer
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
FRenderBuffer::~FRenderBuffer()
{
	Destory();
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	Create
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void FRenderBuffer::Create(FRD_BufferType BufferType, ERenderDeviceUsage Usage, int Flags, int ByteWidth)
{
	Destory();

	m_Type = BufferType;
	m_Flags = Flags;
	m_Usage = Usage;
	m_ByteWidth = ByteWidth;
	m_ByteOffset = 0;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	Create
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void FRenderBuffer::Create(FRenderBuffer* pSharedBuffer, int ByteOffset, int ByteWidth)
{
	F_ASSERT(pSharedBuffer->m_ByteWidth > 0);

	Destory();

	m_Type = pSharedBuffer->m_Type;
	m_Flags = pSharedBuffer->m_Flags;
	m_Usage = pSharedBuffer->m_Usage;
	m_pShare = pSharedBuffer;
	m_ByteWidth = ByteWidth;
	m_ByteOffset = ByteOffset;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	Destory
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void FRenderBuffer::Destory()
{
	if (m_Flags & RD_BUFFERFLAG_FREESYSMEM)
		FDelete [] FAtomicExchange(m_pData, 0x0);

	if (m_pResource)
		m_pResource->OnDestroy();

	m_pShare = 0x0;
	m_pResource = 0x0;
	m_ByteWidth = 0;
	m_ByteOffset = 0;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	SetData
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void FRenderBuffer::SetData(void* pData)
{
	FAtomicExchange(m_pData, pData);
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
	m_Stride = 0;		  
	FMemZero(m_VertexAttribs, sizeof(m_VertexAttribs));
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	~FRenderGeometry
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
FRenderGeometry::~FRenderGeometry()
{
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	Create
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void FRenderGeometry::Create(ERenderDevicePrimitive Primitive, FRenderBuffer* pVB, int iFirst, int nCount)
{
	F_ASSERT(pVB->m_Type == RD_BUFFER_VERTEX);

	m_Primitive = Primitive;
	m_iFirst = iFirst;
	m_nCount = nCount;
	m_pIB = 0x0;
	m_pVB = pVB;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	Create
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void FRenderGeometry::Create(ERenderDevicePrimitive Primitive, FRenderBuffer* pVB, FRenderBuffer* pIB, int iFirst, int nCount)
{
	F_ASSERT(pIB->m_Type == RD_BUFFER_INDEX);
	F_ASSERT(pVB->m_Type == RD_BUFFER_VERTEX);

	m_Primitive = Primitive;
	m_iFirst = iFirst;
	m_nCount = nCount;
	m_pIB = pIB;
	m_pVB = pVB;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	SetVertexAttrib
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void FRenderGeometry::SetVertexAttrib(ERenderDeviceVertexAttrib iAttrib, int ByteOffset, int nComp, ERenderDeviceDataType Type)
{
	F_ASSERT2(ByteOffset < (1<<24), "Byte offset to large");

	uint32 Attrib = 0;
	Attrib |= uint32(ByteOffset);
	Attrib |= uint32(nComp) << 24;
	Attrib |= uint32(Type) << 28;

	m_VertexAttribs[iAttrib] = Attrib;
}
