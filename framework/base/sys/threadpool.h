// ----------------------------------------------------------------
// File: threadpool.h
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#pragma once

#include <framework/base/delegate.h>
#include <framework/base/adt/array.h>
#include <framework/base/adt/smartptr.h>
#include <framework/base/sys/thread.h>
#include <framework/base/sys/mutex.h>

enum
{
	F_THREADPOOL_INVALID_JOB				= -1,		// Invalid job handle
	F_THREADPOOL_THREADS_AUTODETECT			= 0x8000,	// Pass to constructor for autodetection of number of supported hardware threads
};

enum FThreadPoolPriority
{
	F_THREADPOOL_PRIORITY_LOWEST,
	F_THREADPOOL_PRIORITY_LOW,
	F_THREADPOOL_PRIORITY_MED,
	F_THREADPOOL_PRIORITY_HIGH,
	F_THREADPOOL_PRIORITY_HIGHEST,
};

// ----------------------------------------------------------------
// Class:		FThreadPoolJob
// Description: N/A
// ----------------------------------------------------------------
class FThreadPoolJob
{
public:
	virtual ~FThreadPoolJob() { }
	virtual void operator() () pure;
};

// ----------------------------------------------------------------
// Class:		FThreadPool
// Description: N/A
// ----------------------------------------------------------------
class FThreadPool
{
	struct LJobDef
	{
		int32 m_Priority;
		int32 m_hJob;
		FThreadPoolJob* m_pfnJob;
	};

	struct LThreadContext
	{
		LThreadContext() : m_hRunningJob(F_THREADPOOL_INVALID_JOB) { }

		int32 m_hRunningJob;
		FSharedPtr<FThread> m_Thread;
		FThreadPool* m_pThreadPool;
	};

public:
	FThreadPool(int nWorkerThreads);
	~FThreadPool();

	// Schedule a new job and returns a handle to it
	int32 ScheduleJob(FThreadPoolJob*, FThreadPoolPriority Priority = F_THREADPOOL_PRIORITY_MED);
	// Schedule a new job and returns a handle to it
	int32 ScheduleJobWithResult(FThreadPoolJob*, const FDelegate1<FThreadPoolJob*>& FinishedCallback, FThreadPoolPriority Priority = F_THREADPOOL_PRIORITY_MED);
	// Wait for job to complete
	void WaitJob(int32 hJob);
	// Wait for jobs to complete
	void WaitJobs(int32* phJobs, int nJobs);
	// Returns true if job is consumed and false if not
	bool TryWaitJob(int32 hJob);
	// Wait for all jobs to complete
	void WaitAllJobs();

	// Returns the number of worker threads
	int GetNumThreads() const { return m_Threads.GetLength(); }

private:
	// Returns whether a job is consumed or not
	bool IsConsumed(int32 hJob);
	// Returns next job to process
	const LJobDef* FetchNext();
	// Worker thread function
	static void WorkerThread(FThread*, void*);
	// Sort function
	static bool Compare(const LJobDef&, const LJobDef&, void*);

private:
	FArrayPOD<LJobDef> m_JobQueue;
	FArray<LThreadContext> m_Threads;

	FCondition m_JobConsumed;
	FCondition m_JobQueueNotEmpty;
	FMutex m_JobQueueMutex;

	int32 m_hNextHandle;

	bool m_bNeedSort;
	bool m_bTerminating;
	bool m_bSingleThread;
};
