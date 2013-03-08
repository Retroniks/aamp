// ----------------------------------------------------------------
// File: threadpool.cpp
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#include <framework/base/sys/sys.h>
#include "threadpool.h"

//#define THREADPOOL_DISABLE 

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
		const LJobDef* pJobDef = pThreadPool->FetchNext();

		FThreadPoolJob* pfnJob = pJobDef->m_pfnJob;
		pThreadContext->m_hRunningJob = pJobDef->m_hJob;
		pThreadPool->m_JobQueueMutex.Unlock();

		if (pfnJob)
		{
			// Run job
			(*pfnJob)();

			// Delete
			FDelete pfnJob;

			pThreadPool->m_JobQueueMutex.Lock();
			pThreadContext->m_hRunningJob = F_THREADPOOL_INVALID_JOB;
			pThreadPool->m_JobQueueMutex.Unlock();
			pThreadPool->m_JobConsumed.Signal();
		}
	}
}

// ----------------------------------------------------------------
// Function:	Compare
// Description: N/A
// ----------------------------------------------------------------
bool FThreadPool::Compare(const FThreadPool::LJobDef& Job0, const FThreadPool::LJobDef& Job1, void*)
{
	return Job0.m_Priority < Job1.m_Priority;
}

// ----------------------------------------------------------------
// Function:	FThreadPool
// Description: N/A
// ----------------------------------------------------------------
FThreadPool::FThreadPool(int nWorkerThreads)
{
#ifdef THREADPOOL_DISABLE
	nWorkerThreads = 0;
#endif

	if (nWorkerThreads == F_THREADPOOL_THREADS_AUTODETECT)
		nWorkerThreads = FSystem::GetInstance().GetInfo()->m_nHardwareThreads;

	m_bNeedSort = false;
	m_hNextHandle = 0;
	m_bTerminating = false;
	m_bSingleThread = nWorkerThreads <= 0;

	if (!m_bSingleThread)
	{
		m_JobQueue.Reserve(256);
		m_Threads.SetLength(nWorkerThreads);

		for (int i = 0; i < m_Threads.GetLength(); i++)
		{
			m_Threads[i].m_pThreadPool = this;
			m_Threads[i].m_Thread.Reset(FNew FThread);
			m_Threads[i].m_Thread->Create("ThreadPoolWorker", WorkerThread, &m_Threads[i]);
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

	// Delete any remaning jobs
	for (int i = m_JobQueue.GetLength(); i--;)
		FDelete m_JobQueue[i].m_pfnJob;

	m_JobQueue.Clear();
	m_JobQueueMutex.Unlock();

	if (!m_bSingleThread)
	{
		// Wake all worker threads and wait for termination
		m_JobQueueNotEmpty.Broadcast();

		for (int i = 0; i < m_Threads.GetLength(); i++)
			m_Threads[i].m_Thread->Wait();
	}

	m_Threads.Clear();
}

// ----------------------------------------------------------------
// Function:	ScheduleJob
// Description: N/A
// ----------------------------------------------------------------
int32 FThreadPool::ScheduleJob(FThreadPoolJob* pFunc, FThreadPoolPriority Priority)
{
	F_ASSERT(pFunc != nullptr);

	if (m_bSingleThread)
	{
		(*pFunc)();
		FDelete pFunc;
		return F_THREADPOOL_INVALID_JOB;
	}

	LJobDef JobDef;
	JobDef.m_pfnJob = pFunc;
	JobDef.m_Priority = Priority;

	// Acquire mutex
	m_JobQueueMutex.Lock();

	// Assign job handle
	JobDef.m_hJob = m_hNextHandle++;

	// Only flag for sorting if really needed
	if (!m_bNeedSort && m_JobQueue.GetLength() > 0 && m_JobQueue.GetLast().m_Priority > Priority)
		m_bNeedSort = true;

	// Add job definition
	m_JobQueue.PushBack(JobDef);

	// Unlock and signal
	m_JobQueueMutex.Unlock();
	m_JobQueueNotEmpty.Signal();

	return JobDef.m_hJob;
}

// ----------------------------------------------------------------
// Function:	WaitJob
// Description: N/A
// ----------------------------------------------------------------
void FThreadPool::WaitJob(int32 hJob)
{
	if (m_bSingleThread || hJob == F_THREADPOOL_INVALID_JOB)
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
// Function:	WaitJobs
// Description: N/A
// ----------------------------------------------------------------
void FThreadPool::WaitJobs(int32* phJobs, int nJobs)
{
	for (int i = 0; i < nJobs; i++)
		WaitJob(phJobs[i]);
}

// ----------------------------------------------------------------
// Function:	TryWaitJob
// Description: N/A
// ----------------------------------------------------------------
bool FThreadPool::TryWaitJob(int32 hJob)
{
	if (m_bSingleThread || hJob == F_THREADPOOL_INVALID_JOB)
		return true;

	F_SCOPE_LOCK_MUTEX(m_JobQueueMutex);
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
		for (int i = m_Threads.GetLength(); i--;)
		{
			if (m_Threads[i].m_hRunningJob != F_THREADPOOL_INVALID_JOB)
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
	for (int i = m_JobQueue.GetLength(); i--;)
	{
		if (m_JobQueue[i].m_hJob == hJob)
			return false;
	}

	// Check worker threads
	for (int i = m_Threads.GetLength(); i--;)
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
const FThreadPool::LJobDef* FThreadPool::FetchNext()
{
	F_ASSERT(m_JobQueue.IsNonEmpty());

	if (m_bNeedSort)
	{
		m_JobQueue.Sort(Compare, nullptr);
		m_bNeedSort = false;
	}

	const FThreadPool::LJobDef* pJob = &m_JobQueue.GetLast();
	m_JobQueue.PopBack();
	return pJob;
}
