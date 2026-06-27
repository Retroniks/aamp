// ----------------------------------------------------------------
// File: gpu_buffer.cpp
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#include <framework/base/memory/memory.h>
#include "gpu_buffer.h"

// ----------------------------------------------------------------
// Function:	ResolveBuffer
// Description:	Resolve reference-buffer indirection and accumulate byte offset
// ----------------------------------------------------------------
FGpuBuffer* FGpuBuffer::ResolveBuffer(FGpuBuffer* pBuffer, size_t& rByteOffset)
{
	F_ASSERT(pBuffer != nullptr);

	FGpuBuffer* pResolved = pBuffer;
	while (pResolved->m_pReferenceBuffer)
	{
		F_ASSERT(pResolved != pResolved->m_pReferenceBuffer);
		rByteOffset += pResolved->m_Offset;
		pResolved = pResolved->m_pReferenceBuffer;
	}
	return pResolved;
}

// ----------------------------------------------------------------
// Function:	ResolveBuffer
// Description:	Resolve reference-buffer indirection and accumulate byte offset
// ----------------------------------------------------------------
const FGpuBuffer* FGpuBuffer::ResolveBuffer(const FGpuBuffer* pBuffer, size_t& rByteOffset)
{
	F_ASSERT(pBuffer != nullptr);

	const FGpuBuffer* pResolved = pBuffer;
	while (pResolved->m_pReferenceBuffer)
	{
		F_ASSERT(pResolved != pResolved->m_pReferenceBuffer);
		rByteOffset += pResolved->m_Offset;
		pResolved = pResolved->m_pReferenceBuffer;
	}
	return pResolved;
}

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

// ----------------------------------------------------------------
// Function:	FGpuBufferView
// Description:	Construct a view into a reference buffer
// ----------------------------------------------------------------
FGpuBufferView::FGpuBufferView(FGpuBuffer* pReferenceBuffer, size_t Offset, size_t Size)
{
	F_ASSERT(pReferenceBuffer != nullptr);
	F_ASSERT(pReferenceBuffer->GetSize() > 0);

	m_pReferenceBuffer = pReferenceBuffer;
	m_Usage = pReferenceBuffer->GetUsage();
	m_Hint = pReferenceBuffer->GetHint();
	m_Offset = Offset;
	m_Size = Size;
}
