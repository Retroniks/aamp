// ----------------------------------------------------------------
// File: gpu_geometry.h
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#pragma once

#include "gpu_types.h"

class FGpuBuffer;
class FGpuResource;

// ----------------------------------------------------------------
// Class:		FGpuGeometry
// Description: N/A
// ----------------------------------------------------------------
class FGpuGeometry
{
	F_DISALLOW_COPY_AND_ASSIGN(FGpuGeometry);

public:
	FGpuGeometry();
	~FGpuGeometry();

	// Set geometry and primitive topology
	void Create(FGpuPrimitive, FGpuBuffer* pVB, bool bFreeBuffers, int Stride, int iFirst, int nCount);
	// Set geometry and primitive topology
	void Create(FGpuPrimitive, FGpuBuffer* pVB, FGpuBuffer* pIB, bool bFreeBuffers, int Stride, int iFirst, int nCount);
	// Destroy geometry
	void Destroy();
	// Declare vertex attribute properties
	void DeclareVertexAttrib(FRenderVertexAttrib iAttrib, int ByteOffset, int nComponents, FGpuDataType = F_GPU_DATATYPE_FLOAT32);

	// Returns pointer to index buffer
	FGpuBuffer* GetIndexBuffer() { return m_pIB; }
	// Returns pointer to vertex buffer
	FGpuBuffer* GetVertexBuffer() { return m_pVB; }
	// Returns pointer to index buffer
	const FGpuBuffer* GetIndexBuffer() const { return m_pIB; }
	// Returns pointer to vertex buffer
	const FGpuBuffer* GetVertexBuffer() const { return m_pVB; }
	// Returns true if this geometry structure is empty
	bool IsEmpty() const { return m_nCount == 0; }

public:
	FGpuResource* m_pResource;
	FGpuPrimitive m_Primitive;

	FGpuBuffer* m_pIB; // Index buffer
	FGpuBuffer* m_pVB; // Vertex buffer

	uint32 m_VertexAttribs[F_RENDER_MAX_VATTRIB];
	uint32 m_iFirst;
	uint32 m_nCount;
	uint16 m_Stride;
	bool m_bFreeBuffers;
};
