// ----------------------------------------------------------------
// File: gpu_geometry.h
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#pragma once

#include "gpu_types.h"
#include "gpu_resource.h"

class FGpuBuffer;

// ----------------------------------------------------------------
// Class:		FGpuGeometry
// Description:	N/A
// ----------------------------------------------------------------
class FGpuGeometry
{
public:
	struct LVertexAttrib
	{
		uint32 m_Offset;
		uint32 m_nComponents : 8;
		uint32 m_DataType : 8;
		uint32 m_bNormalize : 1;
		uint32 m_bDeclared : 1;
		uint32 _padding_ : 14;
	};
	static_assert(sizeof(LVertexAttrib) == 8);

	// Constructor
	FGpuGeometry();
	// Copy constructor for a non-owning copy
	FGpuGeometry(const FGpuGeometry& Other);
	// Destructor
	~FGpuGeometry();

	// Set geometry and primitive topology
	void Create(FGpuPrimitive, FGpuBuffer* pVB, bool bFreeBuffers, int Stride, int iFirst, int nCount);
	// Set geometry and primitive topology
	void Create(FGpuPrimitive, FGpuBuffer* pVB, FGpuBuffer* pIB, bool bFreeBuffers, int Stride, int iFirst, int nCount, FGpuDataType IndexType = F_GPU_DATATYPE_UINT16);
	// Destroy geometry
	void Destroy();
	// Declare vertex attribute properties
	void DeclareVertexAttrib(FGpuVertexAttrib iAttrib, int ByteOffset, int nComponents, FGpuDataType = F_GPU_DATATYPE_FLOAT32, bool bNormalize = false);

	// Returns pointer to index buffer
	FGpuBuffer* GetIndexBuffer() { return m_pIB; }
	// Returns pointer to vertex buffer
	FGpuBuffer* GetVertexBuffer() { return m_pVB; }
	// Returns pointer to index buffer
	FGpuBuffer* GetIndexBuffer() const { return m_pIB; }
	// Returns pointer to vertex buffer
	FGpuBuffer* GetVertexBuffer() const { return m_pVB; }
	// Returns the primitive topology
	FGpuPrimitive GetPrimitive() const { return m_Primitive; }
	// Returns the index type, either F_GPU_DATATYPE_UINT16 or F_GPU_DATATYPE_UINT32
	FGpuDataType GetIndexType() const { return m_IndexType; }
	// Returns the first element index
	uint32 GetFirst() const { return m_iFirst; }
	// Returns the element count
	uint32 GetCount() const { return m_nCount; }
	// Returns the vertex buffer stride in bytes
	uint16 GetStride() const { return m_Stride; }
	// Returns a pointer to the full vertex attribute array
	const LVertexAttrib* GetVertexAttribs() const { return m_VertexAttribs; }
	// Returns the vertex attribute at the specified index
	const LVertexAttrib& GetVertexAttrib(int iAttrib) const { return m_VertexAttribs[iAttrib]; }
	// Returns true if this geometry structure is empty
	bool IsEmpty() const { return m_nCount == 0; }
	// Returns true when the vertex and index buffers are resident
	bool IsResident() const;

private:
	// Primitive to render
	FGpuPrimitive m_Primitive;
	// Index buffer datatype
	FGpuDataType m_IndexType;
	// Index buffer
	FGpuBuffer* m_pIB;
	// Vertex buffer
	FGpuBuffer* m_pVB;
	// Vertex attributes
	LVertexAttrib m_VertexAttribs[F_GPU_MAX_VERTEX_ATTRIBS];
	// First element index
	uint32 m_iFirst;
	// Element count
	uint32 m_nCount;
	// Vertex buffer stride in bytes
	uint16 m_Stride;
	// Whether to free the vertex and index buffers when this geometry is destroyed
	bool m_bFreeBuffers;
};
