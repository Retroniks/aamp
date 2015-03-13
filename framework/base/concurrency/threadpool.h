// ----------------------------------------------------------------
// File: threadpool.h
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#pragma once

#include <framework/base/containers/array.h>
#include <framework/base/containers/smartptr.h>
#include <framework/base/containers/delegate.h>
#include <framework/base/concurrency/thread.h>
#include <framework/base/concurrency/mutex.h>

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
// Class:		FJob
// Description: N/A
// ----------------------------------------------------------------
class FJob
{
	friend class FThreadPool;

public:
	FJob() : m_Priority(F_THREADPOOL_PRIORITY_MED), m_hJob(-1) { }
	virtual ~FJob() { }
	virtual void operator() () pure;

	// Set job priority, must be set before scheduling
	void SetPriority(FThreadPoolPriority Priority) { m_Priority = Priority; }
	// Set finished callback, must be set before scheduling
	void SetFinishedCallback(const FDelegate1<FJob*>& FinishedCallback) { m_FinishedCallback = FinishedCallback; }

private:
	FDelegate1<FJob*> m_FinishedCallback;
	int32 m_Priority;
	int32 m_hJob;
};

// ----------------------------------------------------------------
// Class:		FJobList
// Description: N/A
// ----------------------------------------------------------------
class FJobList
{
public:
	FJobList() : m_nJobs(0) { }
	
	void operator += (int32 hJob)
	{
		F_ASSERT2(m_nJobs < m_nMaxJobs, "Job list too small");
		m_pJobs[m_nJobs++] = hJob;
	}

	int GetMaxJobs() const { return m_nMaxJobs; }

	int32* m_pJobs;
	int32 m_nJobs;
	int32 m_nMaxJobs;
};

// ----------------------------------------------------------------
// Class:		FJobListStatic
// Description: N/A
// ----------------------------------------------------------------
template <int TMAXJOBS>
class FJobListStatic : public FJobList
{
public:
	FJobListStatic()
	{
		m_pJobs = m_aJobs;
		m_nMaxJobs = TMAXJOBS;
	}

private:
	int32 m_aJobs[TMAXJOBS];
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
	int32 ScheduleJob(FJob*);
	// Wait for job to complete
	void WaitJob(int32 hJob);
	// Wait for job list to complete
	void WaitJobList(FJobList&);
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
	FJob* FetchNext();
	// Worker thread function
	static void WorkerThread(FThread*, void*);
	// Sort function
	static bool Compare(FJob* const&, FJob* const&, void*);

private:
	FArray<FJob*> m_JobQueue;
	FArray<LThreadContext> m_Threads;

	FCondition m_JobConsumed;
	FCondition m_JobQueueNotEmpty;
	FMutex m_JobQueueMutex;

	int32 m_hNextHandle;

	bool m_bNeedSort;
	bool m_bTerminating;
	bool m_bSingleThread;
};
