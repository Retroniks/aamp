// ----------------------------------------------------------------
// File: gpu_geometry.h
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#pragma once

#include "gpu_types.h"

class FRenderBuffer;
class FRenderBackendResource;

// ----------------------------------------------------------------
// Class:		FRenderGeometry
// Description: N/A
// ----------------------------------------------------------------
class FRenderGeometry
{
	F_DISALLOW_COPY_AND_ASSIGN(FRenderGeometry);

public:
	FRenderGeometry();
	~FRenderGeometry();

	// Set geometry and primitive topology
	void Create(FRenderPrimitive, FRenderBuffer* pVB, bool bFreeBuffers, int Stride, int iFirst, int nCount);
	// Set geometry and primitive topology
	void Create(FRenderPrimitive, FRenderBuffer* pVB, FRenderBuffer* pIB, bool bFreeBuffers, int Stride, int iFirst, int nCount);
	// Destroy geometry
	void Destroy();
	// Declare vertex attribute properties
	void DeclareVertexAttrib(FRenderVertexAttrib iAttrib, int ByteOffset, int nComponents, FRenderDataType = F_RENDER_DATATYPE_FLOAT32);

	// Returns pointer to index buffer
	FRenderBuffer* GetIndexBuffer() { return m_pIB; }
	// Returns pointer to vertex buffer
	FRenderBuffer* GetVertexBuffer() { return m_pVB; }
	// Returns pointer to index buffer
	const FRenderBuffer* GetIndexBuffer() const { return m_pIB; }
	// Returns pointer to vertex buffer
	const FRenderBuffer* GetVertexBuffer() const { return m_pVB; }
	// Returns true if this geometry structure is empty
	bool IsEmpty() const { return m_nCount == 0; }

public:
	FRenderBackendResource* m_pResource;
	FRenderPrimitive m_Primitive;

	FRenderBuffer* m_pIB; // Index buffer
	FRenderBuffer* m_pVB; // Vertex buffer

	uint32 m_VertexAttribs[F_RENDER_MAX_VATTRIB];
	uint32 m_iFirst;
	uint32 m_nCount;
	uint16 m_Stride;
	bool m_bFreeBuffers;
};
