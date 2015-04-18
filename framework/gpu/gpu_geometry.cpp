// ----------------------------------------------------------------
// File: gpu_geometry.cpp
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#include <framework/base/memory/memory.h>
#include "gpu_geometry.h"
#include "gpu_buffer.h"

// ----------------------------------------------------------------
// Function:	FGPUGeometry
// Description: N/A
// ----------------------------------------------------------------
FGPUGeometry::FGPUGeometry()
{
	m_pResource = nullptr;
	m_pIB = nullptr;
	m_pVB = nullptr;
	m_iFirst = 0;
	m_nCount = 0;
	m_Stride = 0;
	m_Primitive = F_GPU_PRIMITIVE_TRIANGLE_LIST;
	m_bFreeBuffers = false;

	FMemory::Zero(m_VertexAttribs, sizeof(m_VertexAttribs));
}

// ----------------------------------------------------------------
// Function:	~FGPUGeometry
// Description: N/A
// ----------------------------------------------------------------
FGPUGeometry::~FGPUGeometry()
{
	Destroy();
}

// ----------------------------------------------------------------
// Function:	Create
// Description: N/A
// ----------------------------------------------------------------
void FGPUGeometry::Create(FGPUPrimitive Primitive, FGPUBuffer* pVB, bool bFreeBuffers, int Stride, int iFirst, int nCount)
{
	F_ASSERT(pVB->m_Type == F_GPU_BUFFER_VERTEX);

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
void FGPUGeometry::Create(FGPUPrimitive Primitive, FGPUBuffer* pVB, FGPUBuffer* pIB, bool bFreeBuffers, int Stride, int iFirst, int nCount)
{
	F_ASSERT(pIB->m_Type == F_GPU_BUFFER_INDEX);
	F_ASSERT(pVB->m_Type == F_GPU_BUFFER_VERTEX);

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
void FGPUGeometry::Destroy()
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
void FGPUGeometry::DeclareVertexAttrib(FRenderVertexAttrib iAttrib, int ByteOffset, int nComponents, FGPUDataType Type)
{
	F_ASSERT2(ByteOffset < (1<<24), "Byte offset to large");

	uint32 Attrib = 0;
	Attrib |= uint32(ByteOffset);
	Attrib |= uint32(nComponents) << 24;
	Attrib |= uint32(Type) << 28;

	m_VertexAttribs[iAttrib] = Attrib;
}
