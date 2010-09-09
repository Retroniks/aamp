// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// File: threadpool.cpp
//
// Copyright (C) Markus Buretorp
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

#include "threadpool.h"

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	WorkerThread
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void FThreadPool::WorkerThread(void* pData)
{
	SThreadContext* pThreadContext = (SThreadContext*)pData;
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
		const SJob& Job = pThreadPool->m_JobQueue.GetFirst();

		FThreadPoolJob* pfnJob = Job.m_pfnJob;
		pThreadContext->m_hRunningJob = Job.m_hJob;
		pThreadPool->m_JobQueue.RemoveAt(0);
		pThreadPool->m_JobQueueMutex.Unlock();

		if (pfnJob)
		{
			// Run job
			(*pfnJob)();

			// Delete
			FDelete pfnJob;

			pThreadPool->m_JobQueueMutex.Lock();
			pThreadContext->m_hRunningJob = CONC_INVALID_JOB;
			pThreadPool->m_JobQueueMutex.Unlock();
			pThreadPool->m_JobConsumed.Signal();
		}
	}
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	FThreadPool
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
FThreadPool::FThreadPool(int nWorkerThreads)
{
	m_hNextHandle = 0;
	m_bTerminating = false;
	m_bSingleThread = nWorkerThreads <= 0;

	if (!m_bSingleThread)
	{
		m_JobQueue.Reserve(256);
		m_Threads.SetSize(nWorkerThreads);

		for (int i = 0; i < m_Threads.GetSize(); i++)
		{
			m_Threads[i].m_iThread = i;
			m_Threads[i].m_pThreadPool = this;
			m_Threads[i].m_hThread = FThread_Create(WorkerThread, &m_Threads[i]);
		}
	}

	m_hMainThread = FThread_GetHandle();
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	~FThreadPool
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
FThreadPool::~FThreadPool()
{
	m_JobQueueMutex.Lock();

	// Set terminate flag
	m_bTerminating = true;

	// Delete any remaning jobs
	for (int i = m_JobQueue.GetSize(); i--;)
		FDelete m_JobQueue[i].m_pfnJob;

	m_JobQueue.Clear();
	m_JobQueueMutex.Unlock();

	if (!m_bSingleThread)
	{
		// Wake all worker threads and wait for termination
		m_JobQueueNotEmpty.Broadcast();

		for (int i = 0; i < m_Threads.GetSize(); i++)
			FThread_Wait(m_Threads[i].m_hThread);
	}

	m_Threads.Clear();
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	AddJob
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
int FThreadPool::AddJob(FThreadPoolJob* pFunc, FJobPriority Priority)
{
	F_ASSERT(pFunc != 0x0);
	F_ASSERT(m_hMainThread == FThread_GetHandle());

	if (m_bSingleThread)
	{
		(*pFunc)();
		FDelete pFunc;
		return CONC_INVALID_JOB;
	}

	SJob Job;
	Job.m_hJob = m_hNextHandle++;
	Job.m_pfnJob = pFunc;
	Job.m_Priority = Priority;

	m_JobQueueMutex.Lock();
	m_JobQueue.PushBack(Job);
	m_JobQueueMutex.Unlock();

	m_JobQueueNotEmpty.Signal();

	return Job.m_hJob;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	IsJobDone
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
bool FThreadPool::IsJobDone(int32 hJob)
{
	// Check job queue
	for (int i = m_JobQueue.GetSize(); i--;)
	{
		if (m_JobQueue[i].m_hJob == hJob)
			return false;
	}

	// Check worker threads
	for (int i = m_Threads.GetSize(); i--;)
	{
		if (m_Threads[i].m_hRunningJob == hJob)
			return false;
	}

	return true;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	WaitJob
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void FThreadPool::WaitJob(int32 hJob)
{
	F_ASSERT(m_hMainThread == FThread_GetHandle());

	if (m_bSingleThread || hJob == CONC_INVALID_JOB)
		return;

	m_JobQueueMutex.Lock();

	while (!IsJobDone(hJob))
	{
		// Wait for a job to be consumed
		m_JobConsumed.Wait(m_JobQueueMutex);
	}

	m_JobQueueMutex.Unlock();
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	WaitAllJobs
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void FThreadPool::WaitAllJobs()
{
	F_ASSERT(m_hMainThread == FThread_GetHandle());

	if (m_bSingleThread)
		return;

	m_JobQueueMutex.Lock();

	// This could be implemented more efficient with another condition variable (JobQueueEmpty)
	while (1)
	{
		bool bAllDone = m_JobQueue.IsEmpty();
		for (int i = m_Threads.GetSize(); i--;)
		{
			if (m_Threads[i].m_hRunningJob != CONC_INVALID_JOB)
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
