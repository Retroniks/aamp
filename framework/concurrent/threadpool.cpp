// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// File: threadpool.cpp
//
// Copyright (C) Markus Buretorp
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

#include "threadpool.h"

using namespace NFramework;

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	WorkerThread
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void CThreadPool::WorkerThread(void *pData)
{
	SThreadContext *pContext = (SThreadContext*)pData;
	CThreadPool *pThreadPool = pContext->m_pThreadPool;

	while (1)
	{
		pThreadPool->m_Mutex.Lock();

		if (pThreadPool->m_bTerminating)
		{
			pThreadPool->m_Mutex.Unlock();
			break;
		}

		if (pThreadPool->m_Jobs.IsEmpty())
			pThreadPool->m_Cond.Wait(pThreadPool->m_Mutex);

		CThreadPoolJob *pJobFunc;

		do
		{
			pJobFunc = 0x0;
			
			// Get new job
			if (pThreadPool->m_Jobs.IsNotEmpty())
			{
				const SJob& Job = pThreadPool->m_Jobs.GetFirst();
				pJobFunc = Job.m_pFunc;
				pContext->m_hRunningJob = Job.m_hJob;
				pThreadPool->m_Jobs.RemoveAt(0);
			}

			pThreadPool->m_Mutex.Unlock();

			// Do job
			if (pJobFunc)
			{
				(*pJobFunc)();
				delete pJobFunc;

				pThreadPool->m_Mutex.Lock();
				pContext->m_hRunningJob = CONC_INVALID_JOB;
				pThreadPool->m_CondWait.Broadcast();
			}	
		}
		while (pJobFunc);
	}
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	CThreadPool
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
NFramework::CThreadPool::CThreadPool(int nWorkerThreads)
{
	m_hNextHandle = 0;
	m_bTerminating = false;
	m_bSingleThread = nWorkerThreads <= 0;

	if (!m_bSingleThread)
	{
		m_Jobs.Reserve(256);
		m_Threads.SetSize(nWorkerThreads);

		for (int i = 0; i < m_Threads.GetSize(); i++)
		{
			m_Threads[i].m_iThread = i;
			m_Threads[i].m_pThreadPool = this;
			m_Threads[i].m_hThread = Sys_ThreadCreate(WorkerThread, &m_Threads[i]);
		}
	}

	m_iMainThread = Sys_ThreadGetId();
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	~CThreadPool
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
NFramework::CThreadPool::~CThreadPool()
{
	m_Mutex.Lock();

	// Set terminate flag
	m_bTerminating = true;

	// Delete any remaning jobs
	for (int i = m_Jobs.GetSize(); i--;)
		delete m_Jobs[i].m_pFunc;

	m_Jobs.Clear();
	m_Mutex.Unlock();

	// Signal threads to exit
	if (!m_bSingleThread)
	{
		m_Cond.Broadcast();

		for (int i = 0; i < m_Threads.GetSize(); i++)
			Sys_ThreadWait(m_Threads[i].m_hThread);
	}

	m_Threads.Clear();
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	AddJob
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
int NFramework::CThreadPool::AddJob(CThreadPoolJob *pFunc, EConcPriority Priority)
{
	F_ASSERT(pFunc != 0x0);
	F_ASSERT(m_iMainThread == Sys_ThreadGetId());

	if (m_bSingleThread)
	{
		(*pFunc)();
		delete pFunc;
		return CONC_INVALID_JOB;
	}

	SJob Job;
	Job.m_hJob = m_hNextHandle++;
	Job.m_pFunc = pFunc;
	Job.m_Priority = Priority;

	m_Mutex.Lock();
	m_Jobs.PushBack(Job);
	m_Mutex.Unlock();
	
	m_Cond.Signal();

	return Job.m_hJob;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	IsJobDone
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
bool NFramework::CThreadPool::IsJobDone(int32 hJob)
{
	if (hJob == CONC_INVALID_JOB)
		return true;

	CLock Lock(m_Mutex);

	bool bDone = true;

	for (int i = m_Jobs.GetSize(); i--;)
	{
		if (m_Jobs[i].m_hJob == hJob)
			return false;
	}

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
void NFramework::CThreadPool::WaitJob(int32 hJob)
{
	F_ASSERT(m_iMainThread == Sys_ThreadGetId());

	if (m_bSingleThread || hJob == CONC_INVALID_JOB)
		return;

	while (1)
	{
		if (IsJobDone(hJob))
			return;

		m_MutexWait.Lock();
		m_CondWait.Wait(m_MutexWait);
		m_MutexWait.Unlock();
	}
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	WaitAllJobs
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void NFramework::CThreadPool::WaitAllJobs()
{
	F_ASSERT(m_iMainThread == Sys_ThreadGetId());

	if (m_bSingleThread)
		return;

	while (1)
	{
		m_Mutex.Lock();

		bool bAllDone = m_Jobs.IsEmpty();
		for (int i = m_Threads.GetSize(); i--;)
		{
			if (m_Threads[i].m_hRunningJob != CONC_INVALID_JOB)
			{
				bAllDone = false;
				break;
			}
		}

		m_Mutex.Unlock();

		if (bAllDone)
			return;

		m_MutexWait.Lock();
		m_CondWait.Wait(m_MutexWait);
		m_MutexWait.Unlock();
	}
}
