// ----------------------------------------------------------------
// File: bufferallocator.cpp
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#include <framework/base/memory/memory.h>
#include <framework/graphics/gpu/gpu_context.h>
#include <framework/graphics/gpu/gpu_buffer.h>
#include <framework/graphics/gpu/gpu_geometry.h>
#include "bufferallocator.h"
#include "rendercontext.h"

// ----------------------------------------------------------------
// Function:	FGpuBufferAllocator
// Description:	N/A
// ----------------------------------------------------------------
FGpuBufferAllocator::FGpuBufferAllocator(FGpuContext* pGpuContext, size_t nVertexBufferBytes, size_t nIndexBufferBytes)
{
	const FGpuCapabilities& Capabilities = pGpuContext->GetCapabilities();

	m_IBAllocator.Create(nIndexBufferBytes, nullptr, Capabilities.m_AlignmentIndexBuffer);
	m_VBAllocator.Create(nVertexBufferBytes, nullptr, Capabilities.m_AlignmentVertexBuffer);

	m_pIB = pGpuContext->CreateBuffer({F_GPU_BUFFER_USAGE_INDEX, F_GPU_USAGE_DYNAMIC, nIndexBufferBytes});
	m_pVB = pGpuContext->CreateBuffer({F_GPU_BUFFER_USAGE_VERTEX, F_GPU_USAGE_DYNAMIC, nVertexBufferBytes});

	m_pIBStaging = new uint8 [nIndexBufferBytes];
	m_pVBStaging = new uint8 [nVertexBufferBytes];

	Clear();
}

// ----------------------------------------------------------------
// Function:	~FGpuBufferAllocator
// Description:	N/A
// ----------------------------------------------------------------
FGpuBufferAllocator::~FGpuBufferAllocator()
{
	delete m_pIB;
	delete m_pVB;

	delete[] m_pIBStaging;
	delete[] m_pVBStaging;
}

// ----------------------------------------------------------------
// Function:	Clear
// Description:	N/A
// ----------------------------------------------------------------
void FGpuBufferAllocator::Clear()
{
	m_nFlushedIBBytes = 0;
	m_nFlushedVBBytes = 0;

	m_IBAllocator.Rewind();
	m_VBAllocator.Rewind();
}

// ----------------------------------------------------------------
// Function:	Alloc
// Description:	N/A
// ----------------------------------------------------------------
FGpuBuffer* FGpuBufferAllocator::Alloc(FRenderContext* pRC, uint32 Usage, size_t Size, const void* pData)
{
	if (Usage & F_GPU_BUFFER_USAGE_INDEX)
	{
		const size_t Offset = size_t(m_IBAllocator.Alloc(Size));
		if (pData)
			FMemory::Copy(m_pIBStaging + Offset, pData, Size);
		return pRC->Alloc<FGpuBufferView>(m_pIB, Offset, size_t(Size));
	}

	if (Usage & F_GPU_BUFFER_USAGE_VERTEX)
	{
		const size_t Offset = size_t(m_VBAllocator.Alloc(Size));
		if (pData)
			FMemory::Copy(m_pVBStaging + Offset, pData, Size);
		return pRC->Alloc<FGpuBufferView>(m_pVB, Offset, size_t(Size));
	}

	F_ASSERT(false);
	return nullptr;
}

// ----------------------------------------------------------------
// Function:	FlushUploads
// Description:	Upload staging data appended since the last flush to GPU
// ----------------------------------------------------------------
void FGpuBufferAllocator::FlushUploads(FGpuContext* pGpuContext)
{
	// Only the first flush of a frame may cycle, cycling would discard ranges that submitted passes still reference
	const size_t VBUsed = m_VBAllocator.GetBytesAllocated();
	if (VBUsed > m_nFlushedVBBytes)
	{
		pGpuContext->GetTransferManager()->UploadBufferData(m_pVB, m_pVBStaging + m_nFlushedVBBytes, VBUsed - m_nFlushedVBBytes, m_nFlushedVBBytes, m_nFlushedVBBytes == 0);
		m_nFlushedVBBytes = VBUsed;
	}

	const size_t IBUsed = m_IBAllocator.GetBytesAllocated();
	if (IBUsed > m_nFlushedIBBytes)
	{
		pGpuContext->GetTransferManager()->UploadBufferData(m_pIB, m_pIBStaging + m_nFlushedIBBytes, IBUsed - m_nFlushedIBBytes, m_nFlushedIBBytes, m_nFlushedIBBytes == 0);
		m_nFlushedIBBytes = IBUsed;
	}
}
