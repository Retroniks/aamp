// ----------------------------------------------------------------
// File: threadpool.h
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#pragma once

#include <framework/base/types/handle.h>
#include <framework/base/types/sharedptr.h>
#include <framework/base/container/array.h>
#include <framework/base/concurrency/thread.h>
#include <framework/base/concurrency/mutex.h>

namespace std
{
	template <class> class function;
}

enum class FJobPriority
{
	LOWEST,
	LOW,
	MEDIUM,
	HIGH,
	HIGHEST
};

typedef FHandle<int32, -1> FJobHandle;

// ----------------------------------------------------------------
// Class:		FJob
// Description: N/A
// ----------------------------------------------------------------
class FJob
{
	friend class FThreadPool;

public:
	virtual ~FJob() { }
	virtual void operator() () pure;

	// Set job priority, must be set before scheduling
	void SetPriority(FJobPriority Priority) { m_Priority = (int)Priority; }

private:
	int32 m_Priority = (int)FJobPriority::MEDIUM;
	FJobHandle m_hJob;
};

// ----------------------------------------------------------------
// Class:		FJobList
// Description: N/A
// ----------------------------------------------------------------
class FJobList
{
public:
	void operator += (FJobHandle hJob)
	{
		F_ASSERT_MSG(m_nJobs < m_nMaxJobs, "Job list too small");
		m_pJobs[m_nJobs++] = hJob;
	}

	int GetMaxJobs() const { return m_nMaxJobs; }

	FJobHandle* m_pJobs = nullptr;
	int32 m_nJobs = 0;
	int32 m_nMaxJobs = 0;
};

// ----------------------------------------------------------------
// Class:		FJobListStatic
// Description: N/A
// ----------------------------------------------------------------
template <int TMaxJobs>
class FJobListStatic : public FJobList
{
public:
	FJobListStatic()
	{
		m_pJobs = m_aJobs;
		m_nMaxJobs = TMaxJobs;
	}

private:
	FJobHandle m_aJobs[TMaxJobs];
};

// ----------------------------------------------------------------
// Class:		FThreadPool
// Description: N/A
// ----------------------------------------------------------------
class FThreadPool
{
	struct LThreadContext
	{
		FJobHandle m_hRunningJob;
		FThreadPool* m_pThreadPool = nullptr;
		FSharedPtr<FThread> m_Thread;
	};

public:
	FThreadPool(const char* pName, FThread::LPriority ThreadPriority = FThread::LPriority::NORMAL);
	FThreadPool(const char* pName, int nWorkerThreads, FThread::LPriority ThreadPriority = FThread::LPriority::NORMAL);
	~FThreadPool();

	// Schedule a new job and returns a handle to it
	FJobHandle ScheduleJob(FJob*);
	// Schedule a new job and returns a handle to it
	FJobHandle ScheduleLambda(const std::function<void()>&, FJobPriority Priority = FJobPriority::MEDIUM);
	// Wait for job to complete
	void WaitJob(FJobHandle hJob);
	// Wait for job list to complete
	void WaitJobList(FJobList&);
	// Returns true if job is consumed and false if not
	bool TryWaitJob(FJobHandle hJob);
	// Wait for all jobs to complete
	void WaitAllJobs();

	// Returns the number of worker threads
	int GetNumThreads() const { return m_Threads.GetNum(); }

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
