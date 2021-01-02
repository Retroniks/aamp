// ----------------------------------------------------------------
// File: threadpool.cpp
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#include <functional>
#include <framework/base/system/system.h>
#include "threadpool.h"

//#define F_THREADPOOL_DISABLE

// ----------------------------------------------------------------
// Class:		FLambdaJob
// Description: Helper for executing lambdas
// ----------------------------------------------------------------
class FLambdaJob : public FJob
{
public:
	FLambdaJob(const std::function<void()>& Lambda) : m_Lambda(Lambda)
	{
	}

	void operator() ()
	{
		m_Lambda();
	}

	std::function<void()> m_Lambda;
};

// ----------------------------------------------------------------
// Function:	WorkerThread
// Description: N/A
// ----------------------------------------------------------------
void FThreadPool::WorkerThread(FThread*, void* pData)
{
	LThreadContext* pThreadContext = (LThreadContext*)pData;
	FThreadPool* pThreadPool = pThreadContext->m_pThreadPool;

	while (1)
	{
		pThreadPool->m_JobQueueMutex.Lock();

		while (pThreadPool->m_JobQueue.IsEmpty() && !pThreadPool->m_bTerminating)
		{
			// Job queue is empty - sleep until the queue is non-empty
			pThreadPool->m_JobQueueNotEmpty.Wait(pThreadPool->m_JobQueueMutex);
		}

		if (pThreadPool->m_bTerminating)
		{
			// We are terminating so lets exit thread
			pThreadPool->m_JobQueueMutex.Unlock();
			return;
		}

		// Fetch next job from queue
		FJob* pJob = pThreadPool->FetchNext();

		if (pJob)
		{
			pThreadContext->m_hRunningJob = pJob->m_hJob;
			pThreadPool->m_JobQueueMutex.Unlock();

			// Run job
			(*pJob)();

			// Delete
			delete pJob;

			pThreadPool->m_JobQueueMutex.Lock();
			pThreadContext->m_hRunningJob.Invalidate();
			pThreadPool->m_JobConsumed.Signal();
			pThreadPool->m_JobQueueMutex.Unlock();
		}
	}
}

// ----------------------------------------------------------------
// Function:	Compare
// Description: N/A
// ----------------------------------------------------------------
bool FThreadPool::Compare(FJob* const& pJob0, FJob* const& pJob1, void*)
{
	return pJob0->m_Priority < pJob1->m_Priority;
}

// ----------------------------------------------------------------
// Function:	FThreadPool
// Description: N/A
// ----------------------------------------------------------------
FThreadPool::FThreadPool(const char* pName, FThread::LPriority ThreadPriority) : FThreadPool(pName, FSystem::GetInstance().GetInfo().m_nHardwareThreads, ThreadPriority)
{
}

// ----------------------------------------------------------------
// Function:	FThreadPool
// Description: N/A
// ----------------------------------------------------------------
FThreadPool::FThreadPool(const char* pName, int nWorkerThreads, FThread::LPriority ThreadPriority)
{
#ifdef F_THREADPOOL_DISABLE
	nWorkerThreads = 0;
#endif

	m_bNeedSort = false;
	m_hNextHandle = FJobHandle(0);
	m_bTerminating = false;
	m_bSingleThread = nWorkerThreads <= 0;

	if (!m_bSingleThread)
	{
		m_JobQueue.Reserve(256);
		m_Threads.SetNum(nWorkerThreads);

		for (int i = 0; i < m_Threads.GetNum(); i++)
		{
			char ThreadName[64];
			FStringTools::Format(ThreadName, sizeof(ThreadName), "%s Worker #%i", pName, i);

			m_Threads[i].m_pThreadPool = this;
			m_Threads[i].m_Thread.Reset(new FThread);
			m_Threads[i].m_Thread->Create(ThreadName, WorkerThread, &m_Threads[i], ThreadPriority);
		}
	}
}

// ----------------------------------------------------------------
// Function:	~FThreadPool
// Description: N/A
// ----------------------------------------------------------------
FThreadPool::~FThreadPool()
{
	m_JobQueueMutex.Lock();

	// Set terminate flag
	m_bTerminating = true;

	// Delete any remaining jobs
	for (int i = m_JobQueue.GetNum(); i--;)
		delete m_JobQueue[i];

	m_JobQueue.Clear();
	m_JobQueueMutex.Unlock();

	if (!m_bSingleThread)
	{
		// Wake all worker threads and wait for termination
		m_JobQueueNotEmpty.Broadcast();

		for (int i = 0; i < m_Threads.GetNum(); i++)
			m_Threads[i].m_Thread->Wait();
	}

	m_Threads.Clear();
}

// ----------------------------------------------------------------
// Function:	ScheduleJob
// Description: N/A
// ----------------------------------------------------------------
FJobHandle FThreadPool::ScheduleJob(FJob* pJob)
{
	F_ASSERT(pJob != nullptr);

	if (m_bSingleThread)
	{
		// Execute intermediately
		(*pJob)();
		delete pJob;
		return FJobHandle();
	}

	// Acquire mutex
	m_JobQueueMutex.Lock();

	// Assign job handle
	const FJobHandle hJob(m_hNextHandle++);
	pJob->m_hJob = hJob;

	// Only flag for sorting if really needed
	if (!m_bNeedSort && m_JobQueue.GetNum() > 0 && m_JobQueue.GetLast()->m_Priority > pJob->m_Priority)
		m_bNeedSort = true;

	// Add job to queue
	m_JobQueue.PushBack(pJob);
	pJob = nullptr;

	// Signal and unlock
	m_JobQueueNotEmpty.Signal();
	m_JobQueueMutex.Unlock();

	return hJob;
}

// ----------------------------------------------------------------
// Function:	ScheduleLambda
// Description: N/A
// ----------------------------------------------------------------
FJobHandle FThreadPool::ScheduleLambda(const std::function<void()>& Lambda, FJobPriority Priority)
{
	FJob* pJob = new FLambdaJob(Lambda);
	pJob->SetPriority(Priority);

	return ScheduleJob(pJob);
}

// ----------------------------------------------------------------
// Function:	WaitJob
// Description: N/A
// ----------------------------------------------------------------
void FThreadPool::WaitJob(FJobHandle hJob)
{
	if (m_bSingleThread || hJob.IsInvalid())
		return;

	m_JobQueueMutex.Lock();

	while (!IsConsumed(hJob))
	{
		// Wait for a job to be consumed
		m_JobConsumed.Wait(m_JobQueueMutex);
	}

	m_JobQueueMutex.Unlock();
}

// ----------------------------------------------------------------
// Function:	WaitJobList
// Description: N/A
// ----------------------------------------------------------------
void FThreadPool::WaitJobList(FJobList& rJobList)
{
	for (int i = 0; i < rJobList.m_nJobs; i++)
		WaitJob(rJobList.m_pJobs[i]);

	rJobList.m_nJobs = 0;
}

// ----------------------------------------------------------------
// Function:	TryWaitJob
// Description: N/A
// ----------------------------------------------------------------
bool FThreadPool::TryWaitJob(FJobHandle hJob)
{
	if (m_bSingleThread || hJob.IsInvalid())
		return true;

	F_CRITICAL_SECTION_SCOPE(m_JobQueueMutex);
	return IsConsumed(hJob);
}

// ----------------------------------------------------------------
// Function:	WaitAllJobs
// Description: N/A
// ----------------------------------------------------------------
void FThreadPool::WaitAllJobs()
{
	if (m_bSingleThread)
		return;

	m_JobQueueMutex.Lock();

	// This could be done more efficient with another condition variable (JobQueueEmpty)
	while (1)
	{
		bool bAllDone = m_JobQueue.IsEmpty();
		for (int i = m_Threads.GetNum(); i--;)
		{
			if (m_Threads[i].m_hRunningJob.IsValid())
			{
				bAllDone = false;
				break;
			}
		}

		if (bAllDone)
			break;

		// Wait for a job to be consumed
		m_JobConsumed.Wait(m_JobQueueMutex);
	}

	m_JobQueueMutex.Unlock();
}

// ----------------------------------------------------------------
// Function:	IsConsumed
// Description: N/A
// ----------------------------------------------------------------
bool FThreadPool::IsConsumed(int32 hJob)
{
	// Check job queue
	for (int i = m_JobQueue.GetNum(); i--;)
	{
		if (m_JobQueue[i]->m_hJob == hJob)
			return false;
	}

	// Check worker threads
	for (int i = m_Threads.GetNum(); i--;)
	{
		if (m_Threads[i].m_hRunningJob == hJob)
			return false;
	}

	return true;
}

// ----------------------------------------------------------------
// Function:	FetchNext
// Description: N/A
// ----------------------------------------------------------------
FJob* FThreadPool::FetchNext()
{
	F_ASSERT(m_JobQueue.IsNonEmpty());

	if (m_bNeedSort)
	{
		m_JobQueue.Sort(Compare, nullptr);
		m_bNeedSort = false;
	}

	FJob* pJob = m_JobQueue.GetLast();
	m_JobQueue.PopBack();
	return pJob;
}
