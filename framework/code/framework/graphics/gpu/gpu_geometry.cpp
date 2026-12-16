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
// Description:	N/A
// ----------------------------------------------------------------
FGpuGeometry::FGpuGeometry()
{
	m_pIB = nullptr;
	m_pVB = nullptr;
	m_iFirst = 0;
	m_nCount = 0;
	m_Stride = 0;
	m_Primitive = F_GPU_PRIMITIVE_TRIANGLE_LIST;
	m_IndexType = F_GPU_DATATYPE_UINT16;
	m_bFreeBuffers = false;

	FMemory::Zero(m_VertexAttribs, sizeof(m_VertexAttribs));
}

// ----------------------------------------------------------------
// Function:	FGpuGeometry
// Description:	N/A
// ----------------------------------------------------------------
FGpuGeometry::FGpuGeometry(const FGpuGeometry& Other)
	: m_Primitive(Other.m_Primitive)
	, m_IndexType(Other.m_IndexType)
	, m_pIB(Other.m_pIB)
	, m_pVB(Other.m_pVB)
	, m_iFirst(Other.m_iFirst)
	, m_nCount(Other.m_nCount)
	, m_Stride(Other.m_Stride)
	, m_bFreeBuffers(false)
{
	FMemory::Copy(m_VertexAttribs, Other.m_VertexAttribs, sizeof(m_VertexAttribs));
}

// ----------------------------------------------------------------
// Function:	~FGpuGeometry
// Description:	N/A
// ----------------------------------------------------------------
FGpuGeometry::~FGpuGeometry()
{
	Destroy();
}

// ----------------------------------------------------------------
// Function:	Create
// Description:	N/A
// ----------------------------------------------------------------
void FGpuGeometry::Create(FGpuPrimitive Primitive, FGpuBuffer* pVB, bool bFreeBuffers, int Stride, int iFirst, int nCount)
{
	F_ASSERT(pVB->GetUsage() & F_GPU_BUFFER_USAGE_VERTEX);

	Destroy();

	m_bFreeBuffers = bFreeBuffers;
	m_Primitive = Primitive;
	m_iFirst = iFirst;
	m_nCount = nCount;
	m_Stride = uint16(Stride);
	m_IndexType = F_GPU_DATATYPE_UINT16;
	m_pIB = nullptr;
	m_pVB = pVB;

	FMemory::Zero(m_VertexAttribs, sizeof(m_VertexAttribs));
}

// ----------------------------------------------------------------
// Function:	Create
// Description:	N/A
// ----------------------------------------------------------------
void FGpuGeometry::Create(FGpuPrimitive Primitive, FGpuBuffer* pVB, FGpuBuffer* pIB, bool bFreeBuffers, int Stride, int iFirst, int nCount, FGpuDataType IndexType)
{
	F_ASSERT(IndexType == F_GPU_DATATYPE_UINT16 || IndexType == F_GPU_DATATYPE_UINT32);
	F_ASSERT(pIB->GetUsage() & F_GPU_BUFFER_USAGE_INDEX);
	F_ASSERT(pVB->GetUsage() & F_GPU_BUFFER_USAGE_VERTEX);

	Destroy();

	m_bFreeBuffers = bFreeBuffers;
	m_Primitive = Primitive;
	m_iFirst = iFirst;
	m_nCount = nCount;
	m_Stride = uint16(Stride);
	m_IndexType = IndexType;
	m_pIB = pIB;
	m_pVB = pVB;

	FMemory::Zero(m_VertexAttribs, sizeof(m_VertexAttribs));
}

// ----------------------------------------------------------------
// Function:	Destroy
// Description:	N/A
// ----------------------------------------------------------------
void FGpuGeometry::Destroy()
{
	if (m_bFreeBuffers)
	{
		if (m_pIB)
			m_pIB->Release();
		if (m_pVB)
			m_pVB->Release();

		m_pIB = nullptr;
		m_pVB = nullptr;
		m_bFreeBuffers = false;
	}
}

// ----------------------------------------------------------------
// Function:	IsResident
// Description:	N/A
// ----------------------------------------------------------------
bool FGpuGeometry::IsResident() const
{
	if (m_pVB != nullptr && !m_pVB->IsResident())
		return false;
	if (m_pIB != nullptr && !m_pIB->IsResident())
		return false;

	return true;
}

// ----------------------------------------------------------------
// Function:	DeclareVertexAttrib
// Description:	N/A
// ----------------------------------------------------------------
void FGpuGeometry::DeclareVertexAttrib(FGpuVertexAttrib iAttrib, int ByteOffset, int nComponents, FGpuDataType DataType, bool bNormalize)
{
	LVertexAttrib& rAttrib = m_VertexAttribs[iAttrib];

	rAttrib.m_Offset = ByteOffset;
	rAttrib.m_nComponents = nComponents;
	rAttrib.m_DataType = DataType;
	rAttrib.m_bNormalize = bNormalize;
	rAttrib.m_bDeclared = true;
}
