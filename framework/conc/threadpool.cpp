// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// File: threadpool.cpp
//
// Copyright (C) Markus Buretorp
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

#include <framework/base/system.h>
#include "threadpool.h"

using namespace NFramework;

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	CThreadPool
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
NFramework::CThreadPool::CThreadPool(int nWorkerThreads) : m_hThreads(nWorkerThreads)
{
	m_bSingleThread = true;

	for (int i = 0; i < m_hThreads.GetSize(); i++)
		m_hThreads[i] = Sys_ThreadCreate(0x0, 0x0);
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	~CThreadPool
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
NFramework::CThreadPool::~CThreadPool()
{
	for (int i = 0; i < m_hThreads.GetSize(); i++)
		Sys_ThreadDestroy(m_hThreads[i]);
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	AddJob
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
int NFramework::CThreadPool::AddJob(TFunction0<> &Func, EConcPriority Prio)
{
	if (m_bSingleThread)
	{
		Func();
		return CONC_INVALID_JOB;
	}

	return CONC_INVALID_JOB;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	WaitJob
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
bool NFramework::CThreadPool::WaitJob(int hJob)
{
	if (m_bSingleThread)
		return true;

	if (hJob == CONC_INVALID_JOB)
		return false;

	return true;
}
