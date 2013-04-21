// ----------------------------------------------------------------
// File: threadpool.h
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#pragma once

#include <framework/base/adt/array.h>
#include <framework/base/adt/smartptr.h>
#include <framework/base/adt/delegate.h>
#include <framework/base/conc/thread.h>
#include <framework/base/conc/mutex.h>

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
	friend class FThreadPool;

public:
	FThreadPoolJob() : m_Priority(F_THREADPOOL_PRIORITY_MED), m_hJob(-1) { }
	virtual ~FThreadPoolJob() { }
	virtual void operator() () pure;

	// Set job priority, must be set before scheduling
	void SetPriority(FThreadPoolPriority Priority) { m_Priority = Priority; }
	// Set finished callback, must be set before scheduling
	void SetFinishedCallback(const FDelegate1<FThreadPoolJob*>& FinishedCallback) { m_FinishedCallback = FinishedCallback; }

private:
	FDelegate1<FThreadPoolJob*> m_FinishedCallback;
	int32 m_Priority;
	int32 m_hJob;
};

// ----------------------------------------------------------------
// Class:		FThreadPool
// Description: N/A
// ----------------------------------------------------------------
class FThreadPool
{
	struct LThreadContext
	{
		LThreadContext() : m_hRunningJob(F_THREADPOOL_INVALID_JOB) { }

		int32 m_hRunningJob;
		FSharedPtr<FThread> m_Thread;
		FThreadPool* m_pThreadPool;
	};

public:
	FThreadPool(const char* pName, int nWorkerThreads);
	~FThreadPool();

	// Schedule a new job and returns a handle to it
	int32 ScheduleJob(FThreadPoolJob*);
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
	FThreadPoolJob* FetchNext();
	// Worker thread function
	static void WorkerThread(FThread*, void*);
	// Sort function
	static bool Compare(FThreadPoolJob* const&, FThreadPoolJob* const&, void*);

private:
	FArray<FThreadPoolJob*> m_JobQueue;
	FArray<LThreadContext> m_Threads;

	FCondition m_JobConsumed;
	FCondition m_JobQueueNotEmpty;
	FMutexReentrant m_JobQueueMutex;

	int32 m_hNextHandle;

	bool m_bNeedSort;
	bool m_bTerminating;
	bool m_bSingleThread;
};
