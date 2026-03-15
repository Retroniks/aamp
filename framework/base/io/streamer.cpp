// ----------------------------------------------------------------
// File: streamer.cpp
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#include <atomic>
#include <framework/base/concurrency/mutex.h>
#include <framework/base/concurrency/threadpool.h>
#include <framework/base/container/array.h>
#include <framework/base/system/system.h>
#include "streamer.h"
#include "filestream.h"

// ----------------------------------------------------------------
// Struct:		LRequest
// Description: Internal state for a single async stream request
// ----------------------------------------------------------------
struct FStreamer::LRequest
{
	// Completion callback
	FStreamCallback m_Callback;
	// Source stream, owned by the streamer
	FReader* m_pStream = nullptr;
	// Pool-allocated destination buffer
	void* m_pDest = nullptr;
	// Byte offset into the stream to start reading from
	fint m_Offset = 0;
	// Number of bytes to read
	fint m_nRequestedBytes = 0;
	// Handle for waiting on the thread pool
	FJobHandle m_JobHandle;
	// Mapped job priority
	FJobPriority m_JobPriority = FJobPriority::MEDIUM;
	// Status of the request
	std::atomic<FStreamStatus> m_Status = FStreamStatus::PENDING;
	// Own handle ID
	uint32 m_Id = 0;
};

// ----------------------------------------------------------------
// Function:	ToJobPriority
// Description: N/A
// ----------------------------------------------------------------
static FJobPriority ToJobPriority(FStreamPriority Priority)
{
	switch (Priority)
	{
	case FStreamPriority::LOW:
		return FJobPriority::LOW;
	case FStreamPriority::NORMAL:
		return FJobPriority::MEDIUM;
	case FStreamPriority::HIGH:
		return FJobPriority::HIGH;
	case FStreamPriority::CRITICAL:
		return FJobPriority::HIGHEST;
	}
	F_BREAKPOINT;
	return FJobPriority::MEDIUM;
}

// ----------------------------------------------------------------
// Function:	FStreamer
// Description: N/A
// ----------------------------------------------------------------
FStreamer::FStreamer()
{}

// ----------------------------------------------------------------
// Function:	~FStreamer
// Description: N/A
// ----------------------------------------------------------------
FStreamer::~FStreamer()
{
	Destroy();
}

// ----------------------------------------------------------------
// Function:	Create
// Description: N/A
// ----------------------------------------------------------------
bool FStreamer::Create(FThreadPool& rThreadPool, FStreamingBuffer& rStreamingBuffer)
{
	F_ASSERT_MSG(!IsCreated(), "FStreamer already created");
	m_pThreadPool = &rThreadPool;
	m_pPool = &rStreamingBuffer;
	return true;
}

// ----------------------------------------------------------------
// Function:	Destroy
// Description: N/A
// ----------------------------------------------------------------
void FStreamer::Destroy()
{
	if (!IsCreated())
		return;

	// Save pool pointer before nulling member
	FStreamingBuffer* const pPool = m_pPool;

	m_Mutex.Lock();

	// Cancel and wait for all scheduled requests
	for (LRequest* pRequest : m_Requests)
	{
		if (pRequest->m_JobHandle.IsValid())
			m_pThreadPool->WaitJob(pRequest->m_JobHandle);
		if (pRequest->m_pDest)
			pPool->Free(pRequest->m_pDest);
		delete pRequest->m_pStream;
		delete pRequest;
	}

	// Clean up requests still waiting for pool memory
	for (LRequest* pRequest : m_WaitingRequests)
	{
		if (pRequest->m_pDest)
			pPool->Free(pRequest->m_pDest);
		delete pRequest->m_pStream;
		delete pRequest;
	}

	m_pThreadPool = nullptr;
	m_pPool = nullptr;
	m_Requests.Clear();
	m_WaitingRequests.Clear();
	m_Mutex.Unlock();

	// Drop callbacks that were not dispatched before Destroy
	F_CRITICAL_SECTION_SCOPE(m_DispatchMutex);
	for (int i = 0; i < m_PendingDispatch.GetNum(); i++)
	{
		if (m_PendingDispatch[i].m_pBuffer)
			pPool->Free(m_PendingDispatch[i].m_pBuffer);
	}
	m_PendingDispatch.Clear();
}

// ----------------------------------------------------------------
// Function:	Request
// Description: N/A
// ----------------------------------------------------------------
FStreamHandle FStreamer::Request(FReader* pStream, fint Offset, fint nBytes, FStreamPriority Priority, const FStreamCallback& Callback)
{
	F_ASSERT_MSG(IsCreated(), "FStreamer must be created before submitting requests");
	F_ASSERT_MSG(pStream != nullptr, "pStream must not be null");
	F_ASSERT_MSG(nBytes > 0, "nBytes must be greater than zero");
	F_ASSERT_MSG(Offset >= 0, "Offset must be non-negative");

	// Reject requests that can never fit in the pool
	if (nBytes > fint(m_pPool->GetTotalSize()))
	{
		FLog::Error("FStreamer: request of %lld bytes exceeds pool size of %zu bytes", nBytes, m_pPool->GetTotalSize());
		delete pStream;
		return FStreamHandle();
	}

	// Populate the request and submit under lock
	LRequest* const pRequest = new LRequest();
	pRequest->m_pStream = pStream;
	pRequest->m_Offset = Offset;
	pRequest->m_nRequestedBytes = nBytes;
	pRequest->m_JobPriority = ToJobPriority(Priority);
	pRequest->m_Callback = Callback;

	F_CRITICAL_SECTION_SCOPE(m_Mutex);
	pRequest->m_Id = m_NextId++;
	m_Requests[pRequest->m_Id] = pRequest;
	SubmitOrEnqueue(pRequest);

	return FStreamHandle(pRequest->m_Id);
}

// ----------------------------------------------------------------
// Function:	Request
// Description: N/A
// ----------------------------------------------------------------
FStreamHandle FStreamer::Request(FReader* pStream, fint nBytes, FStreamPriority Priority, const FStreamCallback& Callback)
{
	return Request(pStream, 0, nBytes, Priority, Callback);
}

// ----------------------------------------------------------------
// Function:	Request
// Description: Open and read the entire file into pool memory
// ----------------------------------------------------------------
FStreamHandle FStreamer::Request(const FString& Filepath, FStreamPriority Priority, const FStreamCallback& Callback)
{
	F_ASSERT_MSG(IsCreated(), "FStreamer must be created before submitting requests");

	// Open the file and query its size
	FFileReader* const pFile = new FFileReader();
	if (!pFile->Open(Filepath))
	{
		delete pFile;
		return FStreamHandle();
	}

	// Reject files that can never fit in the pool
	const fint FileSize = pFile->GetSize();
	if (FileSize > fint(m_pPool->GetTotalSize()))
	{
		FLog::Error("FStreamer: request for '%s' (%lld bytes) exceeds pool size of %zu bytes", Filepath.GetPtr(), FileSize, m_pPool->GetTotalSize());
		delete pFile;
		return FStreamHandle();
	}

	// Populate the request and submit under lock
	LRequest* const pRequest = new LRequest();
	pRequest->m_pStream = pFile;
	pRequest->m_Offset = 0;
	pRequest->m_nRequestedBytes = FileSize;
	pRequest->m_JobPriority = ToJobPriority(Priority);
	pRequest->m_Callback = Callback;

	F_CRITICAL_SECTION_SCOPE(m_Mutex);
	pRequest->m_Id = m_NextId++;
	m_Requests[pRequest->m_Id] = pRequest;
	SubmitOrEnqueue(pRequest);

	return FStreamHandle(pRequest->m_Id);
}

// ----------------------------------------------------------------
// Function:	SubmitOrEnqueue
// Description: N/A
// ----------------------------------------------------------------
void FStreamer::SubmitOrEnqueue(LRequest* pRequest)
{
	m_WaitingRequests.PushBack(pRequest);
	ProcessWaitingRequests();
}

// ----------------------------------------------------------------
// Function:	GetStatus
// Description: N/A
// ----------------------------------------------------------------
FStreamStatus FStreamer::GetStatus(FStreamHandle Handle) const
{
	if (Handle.IsInvalid())
		return FStreamStatus::CANCELLED;

	F_CRITICAL_SECTION_SCOPE(m_Mutex);
	const LRequest* const pRequest = FindRequest(Handle);
	return pRequest ? pRequest->m_Status.load() : FStreamStatus::CANCELLED;
}

// ----------------------------------------------------------------
// Function:	Cancel
// Description: N/A
// ----------------------------------------------------------------
bool FStreamer::Cancel(FStreamHandle Handle)
{
	if (Handle.IsInvalid())
		return false;

	F_CRITICAL_SECTION_SCOPE(m_Mutex);
	LRequest* const pRequest = FindRequest(Handle);
	if (!pRequest)
		return false;

	FStreamStatus Expected = FStreamStatus::PENDING;
	return pRequest->m_Status.compare_exchange_strong(Expected, FStreamStatus::CANCELLED);
}

// ----------------------------------------------------------------
// Function:	Wait
// Description: N/A
// ----------------------------------------------------------------
void FStreamer::Wait(FStreamHandle Handle)
{
	if (Handle.IsInvalid())
		return;

	// Spin until the job is scheduled, handles the pool-waiting case
	for (;;)
	{
		m_Mutex.Lock();
		const LRequest* const pRequest = FindRequest(Handle);
		if (!pRequest)
		{
			m_Mutex.Unlock();
			return;
		}
		const FStreamStatus Status = pRequest->m_Status.load();
		const FJobHandle JobHandle = pRequest->m_JobHandle;
		m_Mutex.Unlock();

		// Cancelled while waiting for pool memory, nothing to wait on
		if (Status == FStreamStatus::CANCELLED)
			return;

		if (JobHandle.IsValid())
		{
			m_pThreadPool->WaitJob(JobHandle);
			return;
		}

		FSystem::ThreadYield();
	}
}

// ----------------------------------------------------------------
// Function:	DispatchCallbacks
// Description: N/A
// ----------------------------------------------------------------
void FStreamer::DispatchCallbacks()
{
	// Swap the pending list so workers can keep appending
	FArray<LPendingDispatch> ToDispatch;

	m_DispatchMutex.Lock();
	ToDispatch = FMove(m_PendingDispatch);
	m_DispatchMutex.Unlock();

	for (int i = 0; i < ToDispatch.GetNum(); i++)
	{
		LPendingDispatch& Dispatch = ToDispatch[i];

		// Fire the user callback
		Dispatch.m_Callback(Dispatch.m_Result);

		// Return pool memory and remove the completed request
		if (Dispatch.m_pBuffer)
			m_pPool->Free(Dispatch.m_pBuffer);

		m_Mutex.Lock();
		auto It = m_Requests.Find(Dispatch.m_Result.m_Handle.GetValue());
		if (It.IsValid())
		{
			delete* It;
			m_Requests.Remove(It);
		}

		// Freed memory may unblock waiting requests
		ProcessWaitingRequests();
		m_Mutex.Unlock();
	}
}

// ----------------------------------------------------------------
// Function:	FindRequest
// Description: Find a request by handle, caller must hold m_Mutex
// ----------------------------------------------------------------
FStreamer::LRequest* FStreamer::FindRequest(FStreamHandle Handle) const
{
	auto It = m_Requests.Find(Handle.GetValue());
	return It.IsValid() ? *It : nullptr;
}

// ----------------------------------------------------------------
// Function:	CompareRequestsByPriority
// Description: Sort comparator, higher priority first
// ----------------------------------------------------------------
bool FStreamer::CompareRequestsByPriority(LRequest* const& pA, LRequest* const& pB, void*)
{
	return int(pA->m_JobPriority) > int(pB->m_JobPriority);
}

// ----------------------------------------------------------------
// Function:	ProcessWaitingRequests
// Description: N/A
// ----------------------------------------------------------------
void FStreamer::ProcessWaitingRequests()
{
	if (m_WaitingRequests.GetNum() == 0)
		return;

	// Sort by descending priority so high-priority requests get memory first
	m_WaitingRequests.Sort(CompareRequestsByPriority);

	FArray<LPendingDispatch> CancelledDispatches;
	FArray<LRequest*> StillWaiting;

	// Try to allocate and schedule each waiting request
	for (int i = 0; i < m_WaitingRequests.GetNum(); i++)
	{
		LRequest* const pRequest = m_WaitingRequests[i];

		if (pRequest->m_Status.load() == FStreamStatus::CANCELLED)
		{
			// Cancelled while waiting, clean up and queue callback
			delete pRequest->m_pStream;
			pRequest->m_pStream = nullptr;
			const FStreamResult Result{ FStreamHandle(pRequest->m_Id), FStreamStatus::CANCELLED, nullptr, 0 };
			CancelledDispatches.PushBack({ Result, pRequest->m_Callback, nullptr });
			continue;
		}

		// Try to allocate pool memory, or keep waiting
		void* const pDest = m_pPool->Alloc(size_t(pRequest->m_nRequestedBytes));
		if (pDest)
		{
			pRequest->m_pDest = pDest;
			pRequest->m_JobHandle = m_pThreadPool->Schedule([this, pRequest]()
			{
				ExecuteRequest(pRequest);
			}, pRequest->m_JobPriority);
		}
		else
		{
			StillWaiting.PushBack(pRequest);
		}
	}

	m_WaitingRequests = FMove(StillWaiting);

	// Queue cancelled callbacks for dispatch
	if (CancelledDispatches.GetNum() > 0)
	{
		F_CRITICAL_SECTION_SCOPE(m_DispatchMutex);
		for (int i = 0; i < CancelledDispatches.GetNum(); i++)
			m_PendingDispatch.PushBack(FMove(CancelledDispatches[i]));
	}
}

// ----------------------------------------------------------------
// Function:	ExecuteRequest
// Description: N/A
// ----------------------------------------------------------------
void FStreamer::ExecuteRequest(LRequest* pRequest)
{
	// Transition to IN_FLIGHT, bail if already cancelled
	FStreamStatus Expected = FStreamStatus::PENDING;
	if (!pRequest->m_Status.compare_exchange_strong(Expected, FStreamStatus::IN_FLIGHT))
	{
		// Already cancelled, pool memory freed via m_pBuffer in DispatchCallbacks
		delete pRequest->m_pStream;
		pRequest->m_pStream = nullptr;
		const FStreamResult Result{ FStreamHandle(pRequest->m_Id), FStreamStatus::CANCELLED, nullptr, 0 };
		F_CRITICAL_SECTION_SCOPE(m_DispatchMutex);
		m_PendingDispatch.PushBack({ Result, pRequest->m_Callback, pRequest->m_pDest });
		return;
	}

	FReader& Stream = *pRequest->m_pStream;

	// Seek to the requested offset if needed
	if (pRequest->m_Offset > 0)
	{
		if (!Stream.Seek(FSeekOrigin::BEGIN, pRequest->m_Offset))
		{
			delete pRequest->m_pStream;
			pRequest->m_pStream = nullptr;
			pRequest->m_Status.store(FStreamStatus::FAILED);

			const FStreamResult Result{ FStreamHandle(pRequest->m_Id), FStreamStatus::FAILED, nullptr, 0 };
			F_CRITICAL_SECTION_SCOPE(m_DispatchMutex);
			m_PendingDispatch.PushBack({ Result, pRequest->m_Callback, pRequest->m_pDest });
			return;
		}
	}

	// Perform the read and close the stream
	const fint BytesRead = Stream.Read(pRequest->m_pDest, pRequest->m_nRequestedBytes);

	delete pRequest->m_pStream;
	pRequest->m_pStream = nullptr;

	// Build the result and queue for dispatch on the main thread
	const bool bSuccess = (BytesRead == pRequest->m_nRequestedBytes);
	const FStreamStatus Status = bSuccess ? FStreamStatus::COMPLETED : FStreamStatus::FAILED;
	pRequest->m_Status.store(Status);

	const FStreamResult Result{
		FStreamHandle(pRequest->m_Id),
		Status,
		bSuccess ? static_cast<const uint8*>(pRequest->m_pDest) : nullptr,
		bSuccess ? BytesRead : 0
	};

	F_CRITICAL_SECTION_SCOPE(m_DispatchMutex);
	m_PendingDispatch.PushBack({ Result, pRequest->m_Callback, pRequest->m_pDest });
}

