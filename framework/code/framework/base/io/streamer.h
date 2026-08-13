// ----------------------------------------------------------------
// File: streamer.h
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#pragma once

#include <atomic>
#include <framework/base/types/delegate.h>
#include <framework/base/types/handle.h>
#include <framework/base/types/uniqueptr.h>
#include <framework/base/container/array.h>
#include <framework/base/container/hashmap.h>
#include <framework/base/concurrency/mutex.h>
#include <framework/base/io/memorystream.h>
#include "streamingbuffer.h"

class FString;
class FThreadPool;

using FStreamHandle = FHandle<uint32, 0>;
using FStreamCallback = FDelegate<void(struct FStreamResult&)>;

// Status of an async stream request
enum class FStreamStatus
{
	PENDING,
	IN_FLIGHT,
	COMPLETED,
	FAILED
};

// Priority of an async stream request
enum class FStreamPriority
{
	LOW,
	NORMAL,
	HIGH,
	CRITICAL
};

// Dispatch mode for a stream request
enum class FStreamDispatch
{
	MAIN_THREAD,
	WORKER_THREAD,
};

// ----------------------------------------------------------------
// Struct:		FStreamResult
// Description:	N/A
// ----------------------------------------------------------------
struct FStreamResult
{
	// Handle identifying the request
	FStreamHandle m_Handle;
	// Terminal status of the request
	FStreamStatus m_Status;
	// Reader over the streamed data
	FMemoryReader m_Reader;
};

// ----------------------------------------------------------------
// Struct:		FStreamerQueueInfo
// Description:	Outstanding streaming work
// ----------------------------------------------------------------
struct FStreamerQueueInfo
{
	int m_RequestCount = 0;
	int64 m_Bytes = 0;
};

// ----------------------------------------------------------------
// Class:		FStreamer
// Description:	Async read-only file streamer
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
	};

public:
	FStreamer();
	~FStreamer();

	// Initialize the streamer
	bool Create(FThreadPool& rThreadPool, FStreamingBuffer& rStreamingBuffer);
	// Destroy the streamer, waits for all in-flight requests
	void Destroy();
	// Fire pending main-thread callbacks
	void DispatchCallbacks();

	// Submit an async read of nBytes from the current stream position
	FStreamHandle Request(FReader& rReader, fint nBytes, FStreamPriority Priority, const FStreamCallback& Callback, FStreamDispatch Dispatch);
	// Submit an async read that takes ownership of a reader at its current stream position
	FStreamHandle Request(FUniquePtr<FReader> Reader, fint nBytes, FStreamPriority Priority, const FStreamCallback& Callback, FStreamDispatch Dispatch);
	// Submit an async partial read of nBytes at Offset
	FStreamHandle Request(FReader& rReader, fint Offset, fint nBytes, FStreamPriority Priority, const FStreamCallback& Callback, FStreamDispatch Dispatch);
	// Submit an async read of an entire file
	FStreamHandle Request(const FString& Filepath, FStreamPriority Priority, const FStreamCallback& Callback, FStreamDispatch Dispatch);
	// Cancel a pending request, returns false if already in a terminal state
	bool Cancel(FStreamHandle Handle);
	// Block until the request reaches a terminal state
	void Wait(FStreamHandle Handle);
	// Release pool memory for a completed result and destroy the request
	void Release(FStreamHandle Handle);

	// Returns the current status of a request without blocking
	FStreamStatus GetStatus(FStreamHandle Handle) const;
	// Returns the total number of outstanding requests (submitted but not released)
	int GetRequestCount() const;
	// Returns the number of outstanding requests at the given priority
	int GetRequestCountForPriority(FStreamPriority Priority) const;
	// Returns an approximate unlocked snapshot of requests that have not yet completed and their requested bytes, for diagnostics only
	FStreamerQueueInfo GetQueueInfo() const;
	// Returns the streaming buffer capacity in bytes
	size_t GetBufferSize() const { return m_pPool ? m_pPool->GetTotalSize() : 0; }

private:
	// Returns true if the streamer has been created
	bool IsCreated() const { return m_pThreadPool != nullptr; }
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
	// Guards m_Requests, m_WaitingRequests and m_NextId
	FMutex m_Mutex;
	// Guards m_PendingDispatch
	FMutex m_DispatchMutex;
	// Increasing ID counter (0 == invalid)
	uint32 m_NextId = 1;
	std::atomic<int> m_QueuedRequestCount = 0;
	std::atomic<int64> m_QueuedBytes = 0;
};
