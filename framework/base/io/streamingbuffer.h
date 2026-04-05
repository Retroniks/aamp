// ----------------------------------------------------------------
// File: streamingbuffer.h
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#pragma once

#include <framework/base/concurrency/mutex.h>
#include <framework/base/memory/allocator_tlsf.h>

// ----------------------------------------------------------------
// Class:		FStreamingBuffer
// Description:	Fixed-size memory pool for streaming I/O
// ----------------------------------------------------------------
class FStreamingBuffer
{
	F_DELETE_COPY_MOVE_ASSIGN(FStreamingBuffer);

public:
	FStreamingBuffer();
	~FStreamingBuffer();

	// Pre-allocate nBytes of backing storage
	bool Create(size_t nBytes);
	// Free backing storage
	void Destroy();

	// Thread-safe allocation. Returns null if pool is exhausted
	void* Alloc(size_t nBytes);
	// Thread-safe free
	void Free(void* pPtr);

	// Return total size of the pool in bytes
	size_t GetTotalSize() const { return m_TotalSize; }

private:
	FMemoryAllocatorTLSF m_Allocator;
	FMutex m_Mutex;
	size_t m_TotalSize;
};
