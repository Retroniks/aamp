// ----------------------------------------------------------------
// File: gpu_geometry.cpp
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#include <framework/base/memory/memory.h>
#include "gpu_geometry.h"
#include "gpu_buffer.h"

// ----------------------------------------------------------------
// Function:	FGpuGeometry
// Description: N/A
// ----------------------------------------------------------------
FGpuGeometry::FGpuGeometry()
{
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
// Function:	~FGpuGeometry
// Description: N/A
// ----------------------------------------------------------------
FGpuGeometry::~FGpuGeometry()
{
	Destroy();
}

// ----------------------------------------------------------------
// Function:	Create
// Description: N/A
// ----------------------------------------------------------------
void FGpuGeometry::Create(FGpuPrimitive Primitive, FGpuBuffer* pVB, bool bFreeBuffers, int Stride, int iFirst, int nCount)
{
	F_ASSERT(pVB->m_Type == F_GPU_BUFFER_VERTEX);

	Destroy();

	m_bFreeBuffers = bFreeBuffers;
	m_Primitive = Primitive;
	m_iFirst = iFirst;
	m_nCount = nCount;
	m_Stride = uint16(Stride);
	m_pIB = nullptr;
	m_pVB = pVB;

	FMemory::Zero(m_VertexAttribs, sizeof(m_VertexAttribs));
}

// ----------------------------------------------------------------
// Function:	Create
// Description: N/A
// ----------------------------------------------------------------
void FGpuGeometry::Create(FGpuPrimitive Primitive, FGpuBuffer* pVB, FGpuBuffer* pIB, bool bFreeBuffers, int Stride, int iFirst, int nCount)
{
	F_ASSERT(pIB->m_Type == F_GPU_BUFFER_INDEX);
	F_ASSERT(pVB->m_Type == F_GPU_BUFFER_VERTEX);

	Destroy();

	m_bFreeBuffers = bFreeBuffers;
	m_Primitive = Primitive;
	m_iFirst = iFirst;
	m_nCount = nCount;
	m_Stride = uint16(Stride);
	m_pIB = pIB;
	m_pVB = pVB;

	FMemory::Zero(m_VertexAttribs, sizeof(m_VertexAttribs));
}

// ----------------------------------------------------------------
// Function:	Destroy
// Description: N/A
// ----------------------------------------------------------------
void FGpuGeometry::Destroy()
{
	if (m_bFreeBuffers)
	{
		if (m_pIB)
			m_pIB->Delete();
		if (m_pVB)
			m_pVB->Delete();

		m_pIB = nullptr;
		m_pVB = nullptr;
		m_bFreeBuffers = false;
	}
}

// ----------------------------------------------------------------
// Function:	DeclareVertexAttrib
// Description: N/A
// ----------------------------------------------------------------
void FGpuGeometry::DeclareVertexAttrib(FGpuVertexAttrib iAttrib, int ByteOffset, int nComponents, FGpuDataType DataType, bool bNormalize)
{
	LVertexAttrib& rAttrib = m_VertexAttribs[iAttrib];

	rAttrib.m_ByteOffset = ByteOffset;
	rAttrib.m_nComponents = nComponents;
	rAttrib.m_DataType = DataType;
	rAttrib.m_bNormalize = bNormalize;
	rAttrib.m_bDeclared = true;
}

// ----------------------------------------------------------------
// Function:	PlacementNew
// Description: N/A
// ----------------------------------------------------------------
FGpuGeometry* FGpuGeometry::PlacementNew(void* pPtr)
{
	return FPlacementNew<FGpuGeometry>(pPtr);
}

// ----------------------------------------------------------------
// Function:	NewSharedPtr
// Description: N/A
// ----------------------------------------------------------------
FSharedPtr<FGpuGeometry> FGpuGeometry::NewSharedPtr()
{
	FSharedPtr<FGpuGeometry> Shared(new FGpuGeometry, FGpuResourceDeleter());
	Shared->ClassConstruct(Shared);
	return Shared;
}

// ----------------------------------------------------------------
// Function:	NewUniquePtr
// Description: N/A
// ----------------------------------------------------------------
FUniquePtr<FGpuGeometry, FGpuResourceDeleter> FGpuGeometry::NewUniquePtr()
{
	return FGpuGeometryUniquePtr(new FGpuGeometry);
}
