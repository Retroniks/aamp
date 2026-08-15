// ----------------------------------------------------------------
// File: gpu_buffer.cpp
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#include <framework/base/memory/memory.h>
#include "gpu_buffer.h"

// ----------------------------------------------------------------
// Function:	FGpuBuffer
// Description:	Initialize from a descriptor
// ----------------------------------------------------------------
FGpuBuffer::FGpuBuffer(const FGpuBufferDesc& Desc)
{
	m_Usage = Desc.m_Usage;
	m_Hint = Desc.m_Hint;
	m_Size = Desc.m_Size;
}

// ----------------------------------------------------------------
// Function:	ResolveBuffer
// Description:	Resolve reference-buffer indirection and accumulate byte offset
// ----------------------------------------------------------------
FGpuBuffer* FGpuBuffer::ResolveBuffer(FGpuBuffer* pBuffer, size_t& rByteOffset)
{
	F_ASSERT(pBuffer != nullptr);

	FGpuBuffer* pResolved = pBuffer->ResolveBuffer();
	while (pResolved != nullptr && pResolved->m_pReferenceBuffer != nullptr)
	{
		F_ASSERT(pResolved != pResolved->m_pReferenceBuffer);
		rByteOffset += pResolved->m_Offset;
		pResolved = pResolved->m_pReferenceBuffer->ResolveBuffer();
	}

	// A queued buffer resolves to null until it is resident, drawing from one is gated by FGpuGeometry::IsResident
	F_ASSERT_MSG(pResolved != nullptr, "Using a GPU buffer that is not resident");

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

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

// ----------------------------------------------------------------
// Function:	FGpuTransferBuffer
// Description:	Initialize from a descriptor
// ----------------------------------------------------------------
FGpuTransferBuffer::FGpuTransferBuffer(const FGpuTransferBufferDesc& Desc)
{
	m_Usage = Desc.m_Usage;
	m_Size = Desc.m_Size;
}
