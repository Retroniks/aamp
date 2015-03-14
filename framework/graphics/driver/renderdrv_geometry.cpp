// ----------------------------------------------------------------
// File: renderdrv_geometry.cpp
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#include "renderdrv.h"

// ----------------------------------------------------------------
// Function:	FRenderBuffer
// Description: N/A
// ----------------------------------------------------------------
FRenderBuffer::FRenderBuffer()
{
	m_Type = F_RENDER_BUFFER_UNASSIGNED;
	m_pReferenceBuffer = nullptr;
	m_pResource = nullptr;
	m_ByteWidth = 0;
	m_ByteOffset = 0;
	m_PendingUpdate.m_pLocalData = nullptr;
	m_PendingUpdate.m_bNeedFree = false;
}

// ----------------------------------------------------------------
// Function:	~FRenderBuffer
// Description: N/A
// ----------------------------------------------------------------
FRenderBuffer::~FRenderBuffer()
{
	Destroy();
}

// ----------------------------------------------------------------
// Function:	Create
// Description: N/A
// ----------------------------------------------------------------
void FRenderBuffer::Create(FRenderBufferType Type, FRenderUsage Usage, int ByteWidth)
{
	Destroy();

	m_Type = Type;
	m_Usage = Usage;
	m_ByteWidth = ByteWidth;
	m_ByteOffset = 0;
}

// ----------------------------------------------------------------
// Function:	Create
// Description: N/A
// ----------------------------------------------------------------
void FRenderBuffer::Create(FRenderBuffer* pReferenceBuffer, int ByteOffset, int ByteWidth)
{
	F_ASSERT(pReferenceBuffer->m_ByteWidth > 0);

	Destroy();

	m_Type = pReferenceBuffer->m_Type;
	m_Usage = pReferenceBuffer->m_Usage;
	m_pReferenceBuffer = pReferenceBuffer;
	m_ByteWidth = ByteWidth;
	m_ByteOffset = ByteOffset;
}

// ----------------------------------------------------------------
// Function:	Destroy
// Description: N/A
// ----------------------------------------------------------------
void FRenderBuffer::Destroy()
{
	if (m_PendingUpdate.m_bNeedFree)
		delete [] (uint8*)m_PendingUpdate.m_pLocalData.Exchange(nullptr);

	if (m_pResource)
		m_pResource->OnDestroy();

	m_pResource = nullptr;
	m_ByteWidth = 0;
	m_ByteOffset = 0;
	m_pReferenceBuffer = nullptr;
	m_PendingUpdate.m_pLocalData = nullptr;
	m_PendingUpdate.m_bNeedFree = false;
}

// ----------------------------------------------------------------
// Function:	Update
// Description: N/A
// ----------------------------------------------------------------
void FRenderBuffer::Update(FRenderLocalDataUsage LocalDataUsage, const void* pLocalData, int ByteOffset, int ByteWidth)
{
	if (ByteWidth < 0)
		ByteWidth = m_ByteWidth;

	F_ASSERT2(ByteOffset >= 0 && ByteOffset+ByteWidth <= m_ByteWidth, "Out of bounds");

	const bool bOldPendingDataNeedFree = m_PendingUpdate.m_bNeedFree;

	if (LocalDataUsage == F_RENDER_LOCALDATA_COPY)
	{
		void* pLocalDataCopy = new uint8 [ByteWidth];
		FMemory::Copy(pLocalDataCopy, pLocalData, ByteWidth);
		pLocalData = pLocalDataCopy;
		m_PendingUpdate.m_bNeedFree = true;
	}
	else if (LocalDataUsage == F_RENDER_LOCALDATA_FREE)
	{
		m_PendingUpdate.m_bNeedFree = true;
	}
	else //if (LocalDataUsage == F_RENDER_LOCALDATA_IS_STATIC)
	{
		m_PendingUpdate.m_bNeedFree = false;
	}

	m_PendingUpdate.m_ByteWidth = ByteWidth;
	m_PendingUpdate.m_ByteOffset = ByteOffset;

	const void* pOldPendingData = m_PendingUpdate.m_pLocalData.Exchange(const_cast<void*>(pLocalData));
	if (bOldPendingDataNeedFree)
		delete [] (const uint8*)pOldPendingData;
}

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

// ----------------------------------------------------------------
// Function:	FRenderGeometry
// Description: N/A
// ----------------------------------------------------------------
FRenderGeometry::FRenderGeometry()
{
	m_pResource = nullptr;
	m_pIB = nullptr;
	m_pVB = nullptr;
	m_iFirst = 0;
	m_nCount = 0;
	m_Stride = 0;
	m_Primitive = F_RENDER_PRIMITIVE_TRIANGLE_LIST;
	m_bFreeBuffers = false;

	FMemory::Zero(m_VertexAttribs, sizeof(m_VertexAttribs));
}

// ----------------------------------------------------------------
// Function:	~FRenderGeometry
// Description: N/A
// ----------------------------------------------------------------
FRenderGeometry::~FRenderGeometry()
{
	Destroy();
}

// ----------------------------------------------------------------
// Function:	Create
// Description: N/A
// ----------------------------------------------------------------
void FRenderGeometry::Create(FRenderPrimitive Primitive, FRenderBuffer* pVB, bool bFreeBuffers, int Stride, int iFirst, int nCount)
{
	F_ASSERT(pVB->m_Type == F_RENDER_BUFFER_VERTEX);

	Destroy();

	m_bFreeBuffers = bFreeBuffers;
	m_Primitive = Primitive;
	m_iFirst = iFirst;
	m_nCount = nCount;
	m_Stride = Stride;
	m_pIB = nullptr;
	m_pVB = pVB;

	FMemory::Zero(m_VertexAttribs, sizeof(m_VertexAttribs));
}

// ----------------------------------------------------------------
// Function:	Create
// Description: N/A
// ----------------------------------------------------------------
void FRenderGeometry::Create(FRenderPrimitive Primitive, FRenderBuffer* pVB, FRenderBuffer* pIB, bool bFreeBuffers, int Stride, int iFirst, int nCount)
{
	F_ASSERT(pIB->m_Type == F_RENDER_BUFFER_INDEX);
	F_ASSERT(pVB->m_Type == F_RENDER_BUFFER_VERTEX);

	Destroy();

	m_bFreeBuffers = bFreeBuffers;
	m_Primitive = Primitive;
	m_iFirst = iFirst;
	m_nCount = nCount;
	m_Stride = Stride;
	m_pIB = pIB;
	m_pVB = pVB;

	FMemory::Zero(m_VertexAttribs, sizeof(m_VertexAttribs));
}

// ----------------------------------------------------------------
// Function:	Destroy
// Description: N/A
// ----------------------------------------------------------------
void FRenderGeometry::Destroy()
{
	if (m_bFreeBuffers)
	{
		delete m_pIB;
		delete m_pVB;
		m_pIB = nullptr;
		m_pVB = nullptr;
		m_bFreeBuffers = false;
	}
}

// ----------------------------------------------------------------
// Function:	DeclareVertexAttrib
// Description: N/A
// ----------------------------------------------------------------
void FRenderGeometry::DeclareVertexAttrib(FRenderVertexAttrib iAttrib, int ByteOffset, int nComponents, FRenderDataType Type)
{
	F_ASSERT2(ByteOffset < (1<<24), "Byte offset to large");

	uint32 Attrib = 0;
	Attrib |= uint32(ByteOffset);
	Attrib |= uint32(nComponents) << 24;
	Attrib |= uint32(Type) << 28;

	m_VertexAttribs[iAttrib] = Attrib;
}
