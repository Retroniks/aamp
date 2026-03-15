// ----------------------------------------------------------------
// File: streamer.h
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#pragma once

#include <framework/base/types/handle.h>
#include <framework/base/types/delegate.h>
#include <framework/base/container/string.h>
#include <framework/base/container/array.h>
#include <framework/base/container/hashmap.h>
#include <framework/base/concurrency/threadpool.h>
#include <framework/base/io/stream.h>
#include <framework/base/io/memorystream.h>
#include "streamingbuffer.h"

// Handle identifying an async stream request (0 == invalid)
using FStreamHandle = FHandle<uint32, 0>;
// Completion callback fired on the main thread via DispatchCallbacks()
using FStreamCallback = FDelegate1<const struct FStreamResult&>;

// Status of an async stream request
enum class FStreamStatus
{
	PENDING,
	IN_FLIGHT,
	COMPLETED,
	FAILED,
	CANCELLED
};

// Priority of an async stream request
enum class FStreamPriority
{
	LOW,
	NORMAL,
	HIGH,
	CRITICAL
};

// ----------------------------------------------------------------
// Struct:		FStreamResult
// Description: N/A
// ----------------------------------------------------------------
struct FStreamResult
{
	// Handle identifying the request
	FStreamHandle m_Handle;
	// Terminal status of the request
	FStreamStatus m_Status;
	// Data pointer, valid only during the callback
	const uint8* m_pData;
	// Number of bytes actually read
	fint m_nBytes;
};

// ----------------------------------------------------------------
// Class:		FStreamer
// Description: Async read-only file streamer
// ----------------------------------------------------------------
class FStreamer
{
	F_DELETE_COPY_MOVE_ASSIGN(FStreamer);

	struct LRequest;

	// Pending dispatch entry
	struct LPendingDispatch
	{
		FStreamResult m_Result;
		FStreamCallback m_Callback;
		void* m_pBuffer;
	};

public:
	FStreamer();
	~FStreamer();

	// Initialise the streamer
	bool Create(FThreadPool& rThreadPool, FStreamingBuffer& rStreamingBuffer);
	// Destroy the streamer, waits for all in-flight requests
	void Destroy();
	// Returns true if the streamer has been created
	bool IsCreated() const { return m_pThreadPool != nullptr; }

	// Submit an async read of nBytes from the current position
	FStreamHandle Request(FReader* pStream, fint nBytes, FStreamPriority Priority, const FStreamCallback& Callback);
	// Submit an async partial read of nBytes at Offset
	FStreamHandle Request(FReader* pStream, fint Offset, fint nBytes, FStreamPriority Priority, const FStreamCallback& Callback);
	// Submit an async read of an entire file
	FStreamHandle Request(const FString& Filepath, FStreamPriority Priority, const FStreamCallback& Callback);

	// Returns the current status of a request without blocking
	FStreamStatus GetStatus(FStreamHandle Handle) const;
	// Cancel a pending request, returns false if already in a terminal state
	bool Cancel(FStreamHandle Handle);
	// Block until the request reaches a terminal state
	void Wait(FStreamHandle Handle);
	// Fire pending callbacks and free pool memory. Call once per frame
	void DispatchCallbacks();

private:
	// Find a request by handle, caller must hold m_Mutex
	LRequest* FindRequest(FStreamHandle Handle) const;
	// Try to allocate and schedule, or enqueue. Caller must hold m_Mutex
	void SubmitOrEnqueue(LRequest* pRequest);
	// Execute a single request on a worker thread
	void ExecuteRequest(LRequest* pRequest);
	// Schedule waiting requests that now fit in the pool. Caller must hold m_Mutex
	void ProcessWaitingRequests();
	// Sort comparator, higher priority first
	static bool CompareRequestsByPriority(LRequest* const& pA, LRequest* const& pB, void*);

private:
	// Thread pool used for scheduling read jobs
	FThreadPool* m_pThreadPool = nullptr;
	// Streaming buffer used for pool allocations
	FStreamingBuffer* m_pPool = nullptr;
	// Active requests keyed by handle ID
	FHashMap<uint32, LRequest*> m_Requests;
	// Requests waiting for pool memory
	FArray<LRequest*> m_WaitingRequests;
	// Callbacks waiting to be dispatched on the main thread
	FArray<LPendingDispatch> m_PendingDispatch;
	// Guards m_Requests, m_WaitingRequests, and m_NextId
	FMutex m_Mutex;
	// Guards m_PendingDispatch
	FMutex m_DispatchMutex;
	// Increasing ID counter (0 == invalid)
	uint32 m_NextId = 1;
};
