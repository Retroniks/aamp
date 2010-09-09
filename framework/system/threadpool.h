// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// File: threadpool.h
//
// Copyright (C) Markus Buretorp
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

#ifndef FRAMEWORK_THREADPOOL_H
#define FRAMEWORK_THREADPOOL_H

#include <framework/base/array.h>
#include <framework/base/system.h>
#include <framework/base/function.h>
#include <framework/system/thread.h>

enum
{
	CONC_INVALID_JOB = -1,
	CONC_MAX_DEPENDENCIES = 2,
};

enum FJobPriority
{
	CONC_PRIORITY_LOWEST,
	CONC_PRIORITY_LOW,
	CONC_PRIORITY_MED,
	CONC_PRIORITY_HIGH,
	CONC_PRIORITY_HIGHEST,
};

enum FThreadPoolFlag
{
	FJOB_FLAG_DELETE,
};

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Class:		FThreadPoolJob
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
class FThreadPoolJob : public FFunction0<void>
{
};

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Class:		FThreadPool
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
class FThreadPool
{
	typedef FFunction0<void> ThreadFuncT;

	friend void WorkerThread(void*);

	struct SJob
	{
		int32 			m_Priority;
		int32			m_hJob;
		FThreadPoolJob*	m_pfnJob;
	};

	struct SThreadContext
	{
		SThreadContext() : m_hRunningJob(CONC_INVALID_JOB) { }

		int32			m_hRunningJob;
		int16			m_iThread;
		FThreadHandle	m_hThread;
		FThreadPool*	m_pThreadPool;
	};

public:
	FThreadPool(int nWorkerThreads);
	~FThreadPool();

	// Adds a new job and returns a handle to it
	int32 AddJob(FThreadPoolJob*, FJobPriority Priority = CONC_PRIORITY_MED);
	// Returns true if job is done
	bool IsJobDone(int32 hJob);
	// Wait for job to complete
	void WaitJob(int32 hJob);
	// Wait for all jobs to complete
	void WaitAllJobs();

private:
	static void WorkerThread(void*);

private:
	FArrayPOD<SJob> m_JobQueue;
	FArrayPOD<SThreadContext> m_Threads;

	FCond m_JobConsumed;
	FCond m_JobQueueNotEmpty;
	FMutex m_JobQueueMutex;

	FThreadHandle m_hMainThread;
	int32 m_hNextHandle;

	bool m_bTerminating;
	bool m_bSingleThread;
};

#endif
