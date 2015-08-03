// ----------------------------------------------------------------
// File: gpu_buffer.cpp
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#include <framework/base/memory/memory.h>
#include "gpu_buffer.h"
#include "gpu_resource.h"

// ----------------------------------------------------------------
// Function:	FGpuBuffer
// Description: N/A
// ----------------------------------------------------------------
FGpuBuffer::FGpuBuffer()
{
	m_Type = F_GPU_BUFFER_UNASSIGNED;
	m_pReferenceBuffer = nullptr;
	m_ByteWidth = 0;
	m_ByteOffset = 0;
	m_PendingUpdate.m_pLocalData = nullptr;
	m_PendingUpdate.m_bNeedFree = false;
}

// ----------------------------------------------------------------
// Function:	~FGpuBuffer
// Description: N/A
// ----------------------------------------------------------------
FGpuBuffer::~FGpuBuffer()
{
	Destroy();
}

// ----------------------------------------------------------------
// Function:	Create
// Description: N/A
// ----------------------------------------------------------------
void FGpuBuffer::Create(FGpuBufferType Type, FGpuUsage Usage, int ByteWidth)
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
void FGpuBuffer::Create(FGpuBuffer* pReferenceBuffer, int ByteOffset, int ByteWidth)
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
void FGpuBuffer::Destroy()
{
	if (m_PendingUpdate.m_bNeedFree)
		delete [] m_PendingUpdate.m_pLocalData.Exchange(nullptr);

	delete m_pApiResource.Exchange(nullptr);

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
void FGpuBuffer::Update(FGpuLocalDataUsage LocalDataUsage, const void* pLocalData, int ByteOffset, int ByteWidth)
{
	if (ByteWidth < 0)
		ByteWidth = m_ByteWidth;

	F_ASSERT2(ByteOffset >= 0 && ByteOffset+ByteWidth <= m_ByteWidth, "Out of bounds");

	const bool bOldPendingDataNeedFree = m_PendingUpdate.m_bNeedFree;

	if (LocalDataUsage == F_GPU_LOCALDATA_COPY && ByteWidth > 0)
	{
		void* pLocalDataCopy = new uint8 [ByteWidth];
		FMemory::Copy(pLocalDataCopy, pLocalData, ByteWidth);
		pLocalData = pLocalDataCopy;
		m_PendingUpdate.m_bNeedFree = true;
	}
	else if (LocalDataUsage == F_GPU_LOCALDATA_FREE)
	{
		m_PendingUpdate.m_bNeedFree = true;
	}
	else if (LocalDataUsage == F_GPU_LOCALDATA_STATIC)
	{
		m_PendingUpdate.m_bNeedFree = false;
	}

	m_PendingUpdate.m_ByteWidth = ByteWidth;
	m_PendingUpdate.m_ByteOffset = ByteOffset;

	const uint8* pOldPendingData = m_PendingUpdate.m_pLocalData.Exchange((uint8*)pLocalData);
	if (bOldPendingDataNeedFree)
		delete [] pOldPendingData;
}

// ----------------------------------------------------------------
// Function:	PlacementNew
// Description: N/A
// ----------------------------------------------------------------
FGpuBuffer* FGpuBuffer::PlacementNew(void* pPtr)
{
	return FPlacementNew<FGpuBuffer>(pPtr);
#	pragma push_macro("new")
#	undef new
	return new (pPtr) FGpuBuffer;
#	pragma pop_macro("new")
}

// ----------------------------------------------------------------
// Function:	NewSharedPtr
// Description: N/A
// ----------------------------------------------------------------
FSharedPtr<FGpuBuffer> FGpuBuffer::NewSharedPtr()
{
	FSharedPtr<FGpuBuffer> Shared(new FGpuBuffer, FGpuResourceDeleter());
	Shared->ClassConstruct(Shared);
	return Shared;
}

// ----------------------------------------------------------------
// Function:	NewUniquePtr
// Description: N/A
// ----------------------------------------------------------------
FUniquePtr<FGpuBuffer, FGpuResourceDeleter> FGpuBuffer::NewUniquePtr()
{
	return FGpuBufferUniquePtr(new FGpuBuffer);
}
