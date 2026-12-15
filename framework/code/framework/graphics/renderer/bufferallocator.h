// ----------------------------------------------------------------
// File: bufferallocator.h
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#pragma once

#include <framework/base/memory/allocator_linear.h>
#include <framework/graphics/gpu/gpu_types.h>

class FGpuBuffer;
class FGpuContext;
class FRenderContext;

// ----------------------------------------------------------------
// Class:		FGpuBufferAllocator
// Description:	Incremental GPU memory allocator
// ----------------------------------------------------------------
class FGpuBufferAllocator
{
	F_DELETE_COPY_MOVE_ASSIGN(FGpuBufferAllocator);

public:
	FGpuBufferAllocator(FGpuContext*, size_t nVertexBufferBytes, size_t nIndexBufferBytes);
	~FGpuBufferAllocator();

	// Clear memory
	void Clear();
	// Allocates a dynamic buffer view and copies data into CPU staging. Only valid for one frame
	FGpuBuffer* Alloc(FRenderContext* pRC, uint32 Usage, size_t Size, const void* pData);
	// Upload CPU staging data appended since the last flush, cycling the GPU buffers only on the first flush of a frame
	void FlushUploads(FGpuContext*);

	// Returns the vertex buffer allocator
	const FMemoryAllocatorLinear& GetVertexAllocator() const { return m_VBAllocator; }
	// Returns the index buffer allocator
	const FMemoryAllocatorLinear& GetIndexAllocator() const { return m_IBAllocator; }

private:
	FGpuBuffer* m_pVB = nullptr;
	FGpuBuffer* m_pIB = nullptr;

	uint8* m_pVBStaging = nullptr;
	uint8* m_pIBStaging = nullptr;

	size_t m_nFlushedVBBytes = 0;
	size_t m_nFlushedIBBytes = 0;

	FMemoryAllocatorLinear m_VBAllocator;
	FMemoryAllocatorLinear m_IBAllocator;
};
