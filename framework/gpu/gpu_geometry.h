// ----------------------------------------------------------------
// File: gpu_geometry.h
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#pragma once

#include "gpu_types.h"

class FGPUBuffer;
class FGPUResource;

// ----------------------------------------------------------------
// Class:		FGPUGeometry
// Description: N/A
// ----------------------------------------------------------------
class FGPUGeometry
{
	F_DISALLOW_COPY_AND_ASSIGN(FGPUGeometry);

public:
	FGPUGeometry();
	~FGPUGeometry();

	// Set geometry and primitive topology
	void Create(FGPUPrimitive, FGPUBuffer* pVB, bool bFreeBuffers, int Stride, int iFirst, int nCount);
	// Set geometry and primitive topology
	void Create(FGPUPrimitive, FGPUBuffer* pVB, FGPUBuffer* pIB, bool bFreeBuffers, int Stride, int iFirst, int nCount);
	// Destroy geometry
	void Destroy();
	// Declare vertex attribute properties
	void DeclareVertexAttrib(FRenderVertexAttrib iAttrib, int ByteOffset, int nComponents, FGPUDataType = F_GPU_DATATYPE_FLOAT32);

	// Returns pointer to index buffer
	FGPUBuffer* GetIndexBuffer() { return m_pIB; }
	// Returns pointer to vertex buffer
	FGPUBuffer* GetVertexBuffer() { return m_pVB; }
	// Returns pointer to index buffer
	const FGPUBuffer* GetIndexBuffer() const { return m_pIB; }
	// Returns pointer to vertex buffer
	const FGPUBuffer* GetVertexBuffer() const { return m_pVB; }
	// Returns true if this geometry structure is empty
	bool IsEmpty() const { return m_nCount == 0; }

public:
	FGPUResource* m_pResource;
	FGPUPrimitive m_Primitive;

	FGPUBuffer* m_pIB; // Index buffer
	FGPUBuffer* m_pVB; // Vertex buffer

	uint32 m_VertexAttribs[F_RENDER_MAX_VATTRIB];
	uint32 m_iFirst;
	uint32 m_nCount;
	uint16 m_Stride;
	bool m_bFreeBuffers;
};
