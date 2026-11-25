// ----------------------------------------------------------------
// File: streamer.cpp
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#include <atomic>
#include <framework/base/container/string.h>
#include <framework/base/concurrency/threadpool.h>
#include <framework/base/system/system.h>
#include "streamer.h"
#include "filestream.h"

// ----------------------------------------------------------------
// Struct:		LRequest
// Description:	Internal state for a single async stream request
// ----------------------------------------------------------------
struct FStreamer::LRequest
{
	// Completion callback
	FStreamCallback m_Callback;
	// Dispatch mode
	FStreamDispatch m_Dispatch = FStreamDispatch::MAIN_THREAD;
	// Source reader - non-owning unless m_bOwnsReader is true
	FReader* m_pReader = nullptr;
	// True when this request opened the reader and is responsible for deleting it
	bool m_bOwnsReader = false;
	// Pool-allocated destination buffer
	void* m_pBuffer = nullptr;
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
// Description:	N/A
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
// Description:	N/A
// ----------------------------------------------------------------
FStreamer::FStreamer()
{
}

// ----------------------------------------------------------------
// Function:	~FStreamer
// Description:	N/A
// ----------------------------------------------------------------
FStreamer::~FStreamer()
{
	Destroy();
}

// ----------------------------------------------------------------
// Function:	Create
// Description:	N/A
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
// Description:	N/A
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
		if (pRequest->m_pBuffer)
			pPool->Free(pRequest->m_pBuffer);
		if (pRequest->m_bOwnsReader)
			delete pRequest->m_pReader;

		delete pRequest;
	}

	// Clean up requests still waiting for pool memory
	for (LRequest* pRequest : m_WaitingRequests)
	{
		if (pRequest->m_pBuffer)
			pPool->Free(pRequest->m_pBuffer);
		if (pRequest->m_bOwnsReader)
			delete pRequest->m_pReader;

		delete pRequest;
	}

	m_pThreadPool = nullptr;
	m_pPool = nullptr;
	m_Requests.Clear();
	m_WaitingRequests.Clear();
	m_QueuedRequestCount.store(0, std::memory_order_relaxed);
	m_QueuedBytes.store(0, std::memory_order_relaxed);
	m_Mutex.Unlock();

	// Drop callbacks that were not dispatched before Destroy
	F_CRITICAL_SECTION_SCOPE(m_DispatchMutex);
	m_PendingDispatch.Clear();
}

// ----------------------------------------------------------------
// Function:	DispatchCallbacks
// Description:	N/A
// ----------------------------------------------------------------
void FStreamer::DispatchCallbacks()
{
	// Swap the pending list so workers can keep appending
	m_DispatchMutex.Lock();
	FArray<LPendingDispatch> ToDispatch = FMove(m_PendingDispatch);
	m_DispatchMutex.Unlock();

	for (int i = 0; i < ToDispatch.GetNum(); i++)
		ToDispatch[i].m_Callback(ToDispatch[i].m_Result);
}

// ----------------------------------------------------------------
// Function:	Request
// Description:	N/A
// ----------------------------------------------------------------
FStreamHandle FStreamer::Request(FReader& rReader, fint Offset, fint nBytes, FStreamPriority Priority, const FStreamCallback& Callback, FStreamDispatch Dispatch)
{
	F_ASSERT_MSG(IsCreated(), "FStreamer must be created before submitting requests");
	F_ASSERT_MSG(nBytes > 0, "nBytes must be greater than zero");
	F_ASSERT_MSG(Offset >= 0, "Offset must be non-negative");

	// Reject requests that can never fit in the pool
	if (nBytes > fint(m_pPool->GetTotalSize()))
	{
		FLog::Error("FStreamer: request of %lld bytes exceeds pool size of %zu bytes", nBytes, m_pPool->GetTotalSize());
		return FStreamHandle();
	}

	// Populate the request and submit under lock
	LRequest* const pRequest = new LRequest();
	pRequest->m_pReader = &rReader;
	pRequest->m_bOwnsReader = false;
	pRequest->m_Offset = Offset;
	pRequest->m_nRequestedBytes = nBytes;
	pRequest->m_JobPriority = ToJobPriority(Priority);
	pRequest->m_Callback = Callback;
	pRequest->m_Dispatch = Dispatch;

	F_CRITICAL_SECTION_SCOPE(m_Mutex);
	pRequest->m_Id = m_NextId++;
	m_Requests[pRequest->m_Id] = pRequest;
	m_QueuedRequestCount.fetch_add(1, std::memory_order_relaxed);
	m_QueuedBytes.fetch_add(nBytes, std::memory_order_relaxed);
	SubmitOrEnqueue(pRequest);

	return FStreamHandle(pRequest->m_Id);
}

// ----------------------------------------------------------------
// Function:	Request
// Description:	N/A
// ----------------------------------------------------------------
FStreamHandle FStreamer::Request(FReader& rReader, fint nBytes, FStreamPriority Priority, const FStreamCallback& Callback, FStreamDispatch Dispatch)
{
	return Request(rReader, 0, nBytes, Priority, Callback, Dispatch);
}

// ----------------------------------------------------------------
// Function:	Request
// Description:	Submit an owned reader at the current reader position
// ----------------------------------------------------------------
FStreamHandle FStreamer::Request(FUniquePtr<FReader> Reader, fint nBytes, FStreamPriority Priority, const FStreamCallback& Callback, FStreamDispatch Dispatch)
{
	F_ASSERT_MSG(IsCreated(), "FStreamer must be created before submitting requests");
	F_ASSERT_MSG(Reader.IsValid(), "Reader must be valid");
	F_ASSERT_MSG(nBytes > 0, "nBytes must be greater than zero");

	if (nBytes > fint(m_pPool->GetTotalSize()))
	{
		FLog::Error("FStreamer: request of %lld bytes exceeds pool size of %zu bytes", nBytes, m_pPool->GetTotalSize());
		return FStreamHandle();
	}

	LRequest* const pRequest = new LRequest();
	pRequest->m_pReader = Reader.Release();
	pRequest->m_bOwnsReader = true;
	pRequest->m_Offset = 0;
	pRequest->m_nRequestedBytes = nBytes;
	pRequest->m_JobPriority = ToJobPriority(Priority);
	pRequest->m_Callback = Callback;
	pRequest->m_Dispatch = Dispatch;

	F_CRITICAL_SECTION_SCOPE(m_Mutex);
	pRequest->m_Id = m_NextId++;
	m_Requests[pRequest->m_Id] = pRequest;
	m_QueuedRequestCount.fetch_add(1, std::memory_order_relaxed);
	m_QueuedBytes.fetch_add(nBytes, std::memory_order_relaxed);
	SubmitOrEnqueue(pRequest);

	return FStreamHandle(pRequest->m_Id);
}

// ----------------------------------------------------------------
// Function:	Request
// Description:	Open and read an entire file into pool memory
// ----------------------------------------------------------------
FStreamHandle FStreamer::Request(const FString& Filepath, FStreamPriority Priority, const FStreamCallback& Callback, FStreamDispatch Dispatch)
{
	F_ASSERT_MSG(IsCreated(), "FStreamer must be created before submitting requests");

	FUniquePtr<FFileReader> File(new FFileReader);
	if (!File->Open(Filepath))
		return FStreamHandle();

	const fint FileSize = File->GetSize();
	if (FileSize > fint(m_pPool->GetTotalSize()))
	{
		FLog::Error("FStreamer: request for '%s' (%lld bytes) exceeds pool size of %zu bytes", Filepath.GetPtr(), FileSize, m_pPool->GetTotalSize());
		return FStreamHandle();
	}

	LRequest* const pRequest = new LRequest();
	pRequest->m_pReader = File.Release();
	pRequest->m_bOwnsReader = true;
	pRequest->m_Offset = 0;
	pRequest->m_nRequestedBytes = FileSize;
	pRequest->m_JobPriority = ToJobPriority(Priority);
	pRequest->m_Callback = Callback;
	pRequest->m_Dispatch = Dispatch;

	F_CRITICAL_SECTION_SCOPE(m_Mutex);
	pRequest->m_Id = m_NextId++;
	m_Requests[pRequest->m_Id] = pRequest;
	m_QueuedRequestCount.fetch_add(1, std::memory_order_relaxed);
	m_QueuedBytes.fetch_add(FileSize, std::memory_order_relaxed);
	SubmitOrEnqueue(pRequest);

	return FStreamHandle(pRequest->m_Id);
}

// ----------------------------------------------------------------
// Function:	SubmitOrEnqueue
// Description:	N/A
// ----------------------------------------------------------------
void FStreamer::SubmitOrEnqueue(LRequest* pRequest)
{
	m_WaitingRequests.PushBack(pRequest);
	ProcessWaitingRequests();
}

// ----------------------------------------------------------------
// Function:	Cancel
// Description:	N/A
// ----------------------------------------------------------------
bool FStreamer::Cancel(FStreamHandle Handle)
{
	if (Handle.IsInvalid())
		return false;

	F_CRITICAL_SECTION_SCOPE(m_Mutex);

	auto It = m_Requests.Find(Handle.GetValue());
	if (!It.IsValid())
		return false;

	LRequest* const pRequest = *It;

	// Once scheduled, the job cannot be cancelled
	if (pRequest->m_JobHandle.IsValid())
		return false;

	// Remove from the waiting queue
	for (int i = 0; i < m_WaitingRequests.GetNum(); i++)
	{
		if (m_WaitingRequests[i] == pRequest)
		{
			m_WaitingRequests.RemoveAt(i);
			break;
		}
	}

	const fint RequestedBytes = pRequest->m_nRequestedBytes;
	if (pRequest->m_bOwnsReader)
		delete pRequest->m_pReader;

	delete pRequest;
	m_Requests.Remove(It);
	m_QueuedRequestCount.fetch_sub(1, std::memory_order_relaxed);
	m_QueuedBytes.fetch_sub(RequestedBytes, std::memory_order_relaxed);

	return true;
}

// ----------------------------------------------------------------
// Function:	Wait
// Description:	N/A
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
		const FJobHandle JobHandle = pRequest->m_JobHandle;
		m_Mutex.Unlock();

		if (JobHandle.IsValid())
		{
			m_pThreadPool->WaitJob(JobHandle);
			return;
		}

		FPlatform::ThreadYield();
	}
}

// ----------------------------------------------------------------
// Function:	Release
// Description:	N/A
// ----------------------------------------------------------------
void FStreamer::Release(FStreamHandle Handle)
{
	if (Handle.IsInvalid())
		return;

	F_CRITICAL_SECTION_SCOPE(m_Mutex);
	auto It = m_Requests.Find(Handle.GetValue());
	if (!It.IsValid())
		return;

	LRequest* const pRequest = *It;
	const FStreamStatus Status = pRequest->m_Status.load();
	if (!F_VERIFY(!pRequest->m_JobHandle.IsValid() || Status == FStreamStatus::COMPLETED || Status == FStreamStatus::FAILED))
		return;

	const fint RequestedBytes = pRequest->m_nRequestedBytes;
	// Only a request that never got pool memory is still accounted, a scheduled one is rejected by the check above
	const bool bAccounted = Status == FStreamStatus::PENDING;

	for (int i = 0; i < m_WaitingRequests.GetNum(); i++)
	{
		if (m_WaitingRequests[i] == pRequest)
		{
			m_WaitingRequests.RemoveAt(i);
			break;
		}
	}

	if (pRequest->m_pBuffer)
		m_pPool->Free(pRequest->m_pBuffer);
	if (pRequest->m_bOwnsReader)
		delete pRequest->m_pReader;

	delete pRequest;
	m_Requests.Remove(It);
	if (bAccounted)
	{
		m_QueuedRequestCount.fetch_sub(1, std::memory_order_relaxed);
		m_QueuedBytes.fetch_sub(RequestedBytes, std::memory_order_relaxed);
	}

	// Re-attempt to schedule requests that were waiting for pool memory
	ProcessWaitingRequests();
}
// ----------------------------------------------------------------
// Function:	GetStatus
// Description:	N/A
// ----------------------------------------------------------------
FStreamStatus FStreamer::GetStatus(FStreamHandle Handle) const
{
	if (Handle.IsInvalid())
		return FStreamStatus::COMPLETED;

	F_CRITICAL_SECTION_SCOPE(m_Mutex);
	const LRequest* const pRequest = FindRequest(Handle);
	return pRequest ? pRequest->m_Status.load() : FStreamStatus::COMPLETED;
}

// ----------------------------------------------------------------
// Function:	GetRequestCount
// Description:	N/A
// ----------------------------------------------------------------
int FStreamer::GetRequestCount() const
{
	F_CRITICAL_SECTION_SCOPE(m_Mutex);
	return m_Requests.GetNum();
}

// ----------------------------------------------------------------
// Function:	GetRequestCountForPriority
// Description:	N/A
// ----------------------------------------------------------------
int FStreamer::GetRequestCountForPriority(FStreamPriority Priority) const
{
	const FJobPriority JobPriority = ToJobPriority(Priority);
	F_CRITICAL_SECTION_SCOPE(m_Mutex);
	int nCount = 0;
	for (LRequest* pRequest : m_Requests)
	{
		if (pRequest->m_JobPriority == JobPriority)
			nCount++;
	}
	return nCount;
}

// ----------------------------------------------------------------
// Function:	GetQueueInfo
// Description:	N/A
// ----------------------------------------------------------------
FStreamerQueueInfo FStreamer::GetQueueInfo() const
{
	FStreamerQueueInfo QueueInfo;
	QueueInfo.m_RequestCount = m_QueuedRequestCount.load(std::memory_order_relaxed);
	QueueInfo.m_Bytes = m_QueuedBytes.load(std::memory_order_relaxed);

	return QueueInfo;
}

// ----------------------------------------------------------------
// Function:	FindRequest
// Description:	Find a request by handle, caller must hold m_Mutex
// ----------------------------------------------------------------
FStreamer::LRequest* FStreamer::FindRequest(FStreamHandle Handle) const
{
	auto It = m_Requests.Find(Handle.GetValue());
	return It.IsValid() ? *It : nullptr;
}

// ----------------------------------------------------------------
// Function:	CompareRequestsByPriority
// Description:	Sort comparator, higher priority first
// ----------------------------------------------------------------
bool FStreamer::CompareRequestsByPriority(LRequest* const& pA, LRequest* const& pB, void*)
{
	return int(pA->m_JobPriority) > int(pB->m_JobPriority);
}

// ----------------------------------------------------------------
// Function:	ProcessWaitingRequests
// Description:	N/A
// ----------------------------------------------------------------
void FStreamer::ProcessWaitingRequests()
{
	if (m_WaitingRequests.GetNum() == 0)
		return;

	// Sort by descending priority so high-priority requests get memory first
	m_WaitingRequests.Sort(CompareRequestsByPriority);

	FArray<LRequest*> StillWaiting;

	// Try to allocate and schedule each waiting request
	for (int i = 0; i < m_WaitingRequests.GetNum(); i++)
	{
		LRequest* const pRequest = m_WaitingRequests[i];

		// Try to allocate pool memory, or keep waiting
		void* const pDest = m_pPool->Alloc(size_t(pRequest->m_nRequestedBytes));
		if (pDest)
		{
			pRequest->m_pBuffer = pDest;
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
}

// ----------------------------------------------------------------
// Function:	ExecuteRequest
// Description:	N/A
// ----------------------------------------------------------------
void FStreamer::ExecuteRequest(LRequest* pRequest)
{
	const FStreamDispatch Dispatch = pRequest->m_Dispatch;
	pRequest->m_Status.store(FStreamStatus::IN_FLIGHT);

	// Seek to the requested offset if needed
	if (pRequest->m_Offset > 0)
	{
		if (!pRequest->m_pReader->Seek(FSeekOrigin::BEGIN, pRequest->m_Offset))
		{
			if (pRequest->m_bOwnsReader)
			{
				delete pRequest->m_pReader;
				pRequest->m_pReader = nullptr;
			}

			pRequest->m_Status.store(FStreamStatus::FAILED);
			m_QueuedRequestCount.fetch_sub(1, std::memory_order_relaxed);
			m_QueuedBytes.fetch_sub(pRequest->m_nRequestedBytes, std::memory_order_relaxed);
			FStreamResult Result{ FStreamHandle(pRequest->m_Id), FStreamStatus::FAILED, FMemoryReader() };

			if (Dispatch == FStreamDispatch::WORKER_THREAD)
			{
				pRequest->m_Callback(Result);
			}
			else
			{
				F_CRITICAL_SECTION_SCOPE(m_DispatchMutex);
				m_PendingDispatch.PushBack({ Result, pRequest->m_Callback });
			}
			return;
		}
	}

	// Read data
	const fint BytesRead = pRequest->m_pReader->Read(pRequest->m_pBuffer, pRequest->m_nRequestedBytes);

	// Delete reader it was opened internally for this request
	if (pRequest->m_bOwnsReader)
	{
		delete pRequest->m_pReader;
		pRequest->m_pReader = nullptr;
	}

	// Update status
	const bool bSuccess = BytesRead == pRequest->m_nRequestedBytes;
	const FStreamStatus Status = bSuccess ? FStreamStatus::COMPLETED : FStreamStatus::FAILED;
	pRequest->m_Status.store(Status);
	m_QueuedRequestCount.fetch_sub(1, std::memory_order_relaxed);
	m_QueuedBytes.fetch_sub(pRequest->m_nRequestedBytes, std::memory_order_relaxed);

	// Prepare result and callback
	FStreamResult Result{ FStreamHandle(pRequest->m_Id), Status, bSuccess ? FMemoryReader(pRequest->m_pBuffer, BytesRead) : FMemoryReader() };

	if (Dispatch == FStreamDispatch::WORKER_THREAD)
	{
		pRequest->m_Callback(Result);
	}
	else
	{
		F_CRITICAL_SECTION_SCOPE(m_DispatchMutex);
		m_PendingDispatch.PushBack({ Result, pRequest->m_Callback });
	}
}
