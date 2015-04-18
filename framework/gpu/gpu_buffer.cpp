// ----------------------------------------------------------------
// File: gpu_buffer.cpp
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#include <framework/base/memory/memory.h>
#include "gpu_buffer.h"
#include "gpu_resource.h"

// ----------------------------------------------------------------
// Function:	FRenderBuffer
// Description: N/A
// ----------------------------------------------------------------
FRenderBuffer::FRenderBuffer()
{
	m_Type = F_RENDER_BUFFER_UNASSIGNED;
	m_pReferenceBuffer = nullptr;
	m_pResource = nullptr;
	m_ByteWidth = 0;
	m_ByteOffset = 0;
	m_PendingUpdate.m_pLocalData = nullptr;
	m_PendingUpdate.m_bNeedFree = false;
}

// ----------------------------------------------------------------
// Function:	~FRenderBuffer
// Description: N/A
// ----------------------------------------------------------------
FRenderBuffer::~FRenderBuffer()
{
	Destroy();
}

// ----------------------------------------------------------------
// Function:	Create
// Description: N/A
// ----------------------------------------------------------------
void FRenderBuffer::Create(FRenderBufferType Type, FRenderUsage Usage, int ByteWidth)
{
	Destroy();

	m_Type = Type;
	m_Usage = Usage;
	m_ByteWidth = ByteWidth;
	m_ByteOffset = 0;
}

// ----------------------------------------------------------------
// Function:	Create
// Description: N/A
// ----------------------------------------------------------------
void FRenderBuffer::Create(FRenderBuffer* pReferenceBuffer, int ByteOffset, int ByteWidth)
{
	F_ASSERT(pReferenceBuffer->m_ByteWidth > 0);

	Destroy();

	m_Type = pReferenceBuffer->m_Type;
	m_Usage = pReferenceBuffer->m_Usage;
	m_pReferenceBuffer = pReferenceBuffer;
	m_ByteWidth = ByteWidth;
	m_ByteOffset = ByteOffset;
}

// ----------------------------------------------------------------
// Function:	Destroy
// Description: N/A
// ----------------------------------------------------------------
void FRenderBuffer::Destroy()
{
	if (m_PendingUpdate.m_bNeedFree)
		delete [] (uint8*)m_PendingUpdate.m_pLocalData.Exchange(nullptr);

	if (m_pResource)
		m_pResource->OnDestroy();

	m_pResource = nullptr;
	m_ByteWidth = 0;
	m_ByteOffset = 0;
	m_pReferenceBuffer = nullptr;
	m_PendingUpdate.m_pLocalData = nullptr;
	m_PendingUpdate.m_bNeedFree = false;
}

// ----------------------------------------------------------------
// Function:	Update
// Description: N/A
// ----------------------------------------------------------------
void FRenderBuffer::Update(FRenderLocalDataUsage LocalDataUsage, const void* pLocalData, int ByteOffset, int ByteWidth)
{
	if (ByteWidth < 0)
		ByteWidth = m_ByteWidth;

	F_ASSERT2(ByteOffset >= 0 && ByteOffset+ByteWidth <= m_ByteWidth, "Out of bounds");

	const bool bOldPendingDataNeedFree = m_PendingUpdate.m_bNeedFree;

	if (LocalDataUsage == F_RENDER_LOCALDATA_COPY)
	{
		void* pLocalDataCopy = new uint8 [ByteWidth];
		FMemory::Copy(pLocalDataCopy, pLocalData, ByteWidth);
		pLocalData = pLocalDataCopy;
		m_PendingUpdate.m_bNeedFree = true;
	}
	else if (LocalDataUsage == F_RENDER_LOCALDATA_FREE)
	{
		m_PendingUpdate.m_bNeedFree = true;
	}
	else //if (LocalDataUsage == F_RENDER_LOCALDATA_IS_STATIC)
	{
		m_PendingUpdate.m_bNeedFree = false;
	}

	m_PendingUpdate.m_ByteWidth = ByteWidth;
	m_PendingUpdate.m_ByteOffset = ByteOffset;

	const void* pOldPendingData = m_PendingUpdate.m_pLocalData.Exchange(const_cast<void*>(pLocalData));
	if (bOldPendingDataNeedFree)
		delete [] (const uint8*)pOldPendingData;
}
