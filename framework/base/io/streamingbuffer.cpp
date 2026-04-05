// ----------------------------------------------------------------
// File: streamingbuffer.cpp
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#include <framework/base/concurrency/mutex.h>
#include <framework/base/memory/allocator_tlsf.h>
#include "streamingbuffer.h"

// ----------------------------------------------------------------
// Function:	FStreamingBuffer
// Description:	N/A
// ----------------------------------------------------------------
FStreamingBuffer::FStreamingBuffer() : m_TotalSize(0)
{
}

// ----------------------------------------------------------------
// Function:	~FStreamingBuffer
// Description:	N/A
// ----------------------------------------------------------------
FStreamingBuffer::~FStreamingBuffer()
{
	Destroy();
}

// ----------------------------------------------------------------
// Function:	Create
// Description:	N/A
// ----------------------------------------------------------------
bool FStreamingBuffer::Create(size_t nBytes)
{
	F_ASSERT_MSG(m_TotalSize == 0, "FStreamingBuffer already created");
	F_ASSERT_MSG(nBytes > 0, "Pool size must be greater than zero");

	if (!m_Allocator.Create(nBytes))
		return false;

	m_TotalSize = nBytes;
	return true;
}

// ----------------------------------------------------------------
// Function:	Destroy
// Description:	N/A
// ----------------------------------------------------------------
void FStreamingBuffer::Destroy()
{
	F_CRITICAL_SECTION_SCOPE(m_Mutex);
	m_Allocator.Destroy();
	m_TotalSize = 0;
}

// ----------------------------------------------------------------
// Function:	Alloc
// Description:	N/A
// ----------------------------------------------------------------
void* FStreamingBuffer::Alloc(size_t nBytes)
{
	F_ASSERT_MSG(m_TotalSize > 0, "FStreamingBuffer must be created before allocating");
	F_CRITICAL_SECTION_SCOPE(m_Mutex);
	return m_Allocator.TryAlloc(nBytes);
}

// ----------------------------------------------------------------
// Function:	Free
// Description:	N/A
// ----------------------------------------------------------------
void FStreamingBuffer::Free(void* pPtr)
{
	F_CRITICAL_SECTION_SCOPE(m_Mutex);
	m_Allocator.Free(pPtr);
}
