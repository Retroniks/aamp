// ----------------------------------------------------------------
// File: gpu_geometry.h
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#pragma once

#include <framework/base/types/uniqueptr.h>
#include "gpu_types.h"
#include "gpu_resource.h"

class FGpuBuffer;

// ----------------------------------------------------------------
// Class:		FGpuGeometry
// Description: N/A
// ----------------------------------------------------------------
class FGpuGeometry : public FGpuResource
{
	F_CLASS_DECLARE(FGpuGeometry, FGpuResource);
	F_ALLOW_PLACEMENT_NEW();

	FGpuGeometry();

public:
	struct LVertexAttrib
	{
		uint32 m_ByteOffset;
		uint32 m_nComponents : 8;
		uint32 m_DataType : 8;
		uint32 m_bNormalize : 1;
		uint32 m_bDeclared : 1;
		uint32 _padding_ : 14;
	};
	static_assert(sizeof(LVertexAttrib) == 8);

	~FGpuGeometry();

	// Set geometry and primitive topology
	void Create(FGpuPrimitive, FGpuBuffer* pVB, bool bFreeBuffers, int Stride, int iFirst, int nCount);
	// Set geometry and primitive topology
	void Create(FGpuPrimitive, FGpuBuffer* pVB, FGpuBuffer* pIB, bool bFreeBuffers, int Stride, int iFirst, int nCount);
	// Destroy geometry
	void Destroy();
	// Declare vertex attribute properties
	void DeclareVertexAttrib(FGpuVertexAttrib iAttrib, int ByteOffset, int nComponents, FGpuDataType = F_GPU_DATATYPE_FLOAT32, bool bNormalize = false);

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

	// Creates a new instance
	static FGpuGeometry* New() { return new FGpuGeometry; }
	// Creates a new instance
	static FGpuGeometry* PlacementNew(void* pPtr);
	// Creates a new shared pointer instance
	static FSharedPtr<FGpuGeometry> NewSharedPtr();
	// Creates a new unique pointer instance
	static FUniquePtr<FGpuGeometry, FGpuResourceDeleter> NewUniquePtr();

public:
	FGpuPrimitive m_Primitive;

	FGpuBuffer* m_pIB; // Index buffer
	FGpuBuffer* m_pVB; // Vertex buffer

	LVertexAttrib m_VertexAttribs[F_GPU_MAX_VATTRIB];
	uint32 m_iFirst;
	uint32 m_nCount;
	uint16 m_Stride;
	bool m_bFreeBuffers;
};

typedef FUniquePtr<FGpuGeometry, FGpuResourceDeleter> FGpuGeometryUniquePtr;
