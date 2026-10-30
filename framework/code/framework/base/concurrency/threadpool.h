// ----------------------------------------------------------------
// File: threadpool.h
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#pragma once

#include <atomic>
#include <functional>
#include <framework/base/types/handle.h>
#include <framework/base/types/sharedptr.h>
#include <framework/base/container/array.h>
#include <framework/base/container/arrayview.h>
#include <framework/base/container/staticstring.h>
#include <framework/base/concurrency/thread.h>
#include <framework/base/concurrency/mutex.h>

class FThreadPool;

using FJobHandle = FHandle<int32, -1>;
using FJobNodeHandle = FHandle<int32, -1>;

// Job priority levels
enum class FJobPriority : uint8
{
	LOWEST,
	LOW,
	MEDIUM,
	HIGH,
	HIGHEST
};

// Job ownership
enum class FJobOwner : uint8
{
	// Deleted by the thread pool when finished or discarded
	THREAD_POOL,
	// Called is responsible for deleting the job
	CALLER
};

// ----------------------------------------------------------------
// Class:		FJob
// Description:	N/A
// ----------------------------------------------------------------
class FJob
{
	friend class FThreadPool;

public:
	// Job destructor
	virtual ~FJob() = default;
	// Job execution function
	virtual void operator() () pure;

	// Set job priority, must be set before scheduling
	void SetPriority(FJobPriority Priority) { m_Priority = Priority; }
	// Get job priority
	FJobPriority GetPriority() const { return m_Priority; }
	// Get who owns and deletes the job
	FJobOwner GetOwner() const { return m_Owner; }

protected:
	explicit FJob(FJobOwner Owner = FJobOwner::THREAD_POOL) : m_Owner(Owner) { }

private:
	FJobHandle m_hJob;
	FJobPriority m_Priority = FJobPriority::MEDIUM;
	const FJobOwner m_Owner;
};

// ----------------------------------------------------------------
// Class:		FJobIndexer
// Description:	Hands out the indices of an indexed job to workers
// ----------------------------------------------------------------
class FJobIndexer
{
public:
	FJobIndexer(std::atomic<int>* pNext, int nCount) : m_pNext(pNext), m_nCount(nCount), m_iIndex(-1) { }

	// Takes the next index and returns false when no index is left
	F_INLINE bool Next();
	// Returns the index taken by the last successful Next
	F_INLINE int GetIndex() const { return m_iIndex; }
	// Stops every worker from taking more indices, the ones already taken still run
	F_INLINE void Abort() { m_pNext->store(m_nCount, std::memory_order_relaxed); }

private:
	std::atomic<int>* m_pNext;
	int m_nCount;
	int m_iIndex;
};

// ----------------------------------------------------------------
// Function:	Next
// Description:	N/A
// ----------------------------------------------------------------
bool FJobIndexer::Next()
{
	// Each worker takes at most one index past the end, so the counter cannot overflow
	const int iIndex = m_pNext->fetch_add(1, std::memory_order_relaxed);
	if (iIndex >= m_nCount)
		return false;

	m_iIndex = iIndex;

	return true;
}

// ----------------------------------------------------------------
// Class:		FJobGraph
// Description:	Manages a graph of jobs with dependencies. Jobs are
//				scheduled when all their dependencies complete.
// ----------------------------------------------------------------
class FJobGraph
{
	friend class FThreadPool;

	struct LGraphNode
	{
		// Job name for visualization
		FStaticString m_Name;
		// Job to execute
		FJob* m_pJob = nullptr;
		// Handle when scheduled to thread pool
		FJobHandle m_hScheduledJob;
		// Indices of nodes this node depends on
		FArrayInplace<FJobNodeHandle, 4> m_Dependencies;
		// Indices of nodes that depend on this node
		FArrayInplace<FJobNodeHandle, 4> m_Dependents;
		// Count of dependencies not yet completed
		int m_nPendingDependencies = 0;
		// Whether this job has completed
		bool m_bCompleted = false;
	};

public:
	FJobGraph();
	~FJobGraph();

	// Add a job to the graph and return a handle to it
	FJobNodeHandle AddJob(const FStaticString& Name, FJob* pJob);
	// Add a lambda job to the graph and return a handle to it
	FJobNodeHandle AddLambda(const FStaticString& Name, const std::function<void()>& Lambda, FJobPriority Priority = FJobPriority::MEDIUM);
	// Add a link ensuring that hSuccessor will not run until hPredecessor completes
	void AddLink(FJobNodeHandle hPredecessor, FJobNodeHandle hSuccessor);
	// Returns true if all jobs are complete
	bool IsComplete() const;
	// Reset the graph to empty state for reuse
	void Reset();
	// Write the graph to a DGML file for visualization
	bool WriteDGML(const class FString& Filename) const;

private:
	// Called when a job completes to schedule dependent jobs
	void OnJobComplete(int iNode);
	// Schedule a single node if ready
	void TryScheduleNode(int iNode);
	// Validate graph integrity (cycles, duplicates, etc.) - asserts on failure
	void Validate() const;
	// Wrapper job that notifies graph on completion
	class LGraphJobWrapper;

private:
	FThreadPool* m_pThreadPool = nullptr;
	FArray<LGraphNode> m_Nodes;
	FMutex m_Mutex;
	FCondition m_AllComplete;
	int m_nPendingJobs = 0;
	std::atomic<bool> m_bScheduled = false;
};

// ----------------------------------------------------------------
// Class:		FThreadPool
// Description:	N/A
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
	// Create thread pool with default number of worker threads
	FThreadPool(const char* pName, FThread::LPriority ThreadPriority = FThread::LPriority::NORMAL);
	// Create thread pool with specified number of worker threads
	FThreadPool(const char* pName, int nWorkerThreads, FThread::LPriority ThreadPriority = FThread::LPriority::NORMAL);
	// Destructor
	~FThreadPool();

	// Schedule a job and returns a handle to it
	FJobHandle Schedule(FJob*);
	// Schedule a lambda job and returns a handle to it
	FJobHandle Schedule(const std::function<void()>&, FJobPriority Priority = FJobPriority::MEDIUM);
	// Wait for job to complete
	void WaitJob(FJobHandle hJob);
	// Wait for array of job to complete
	void WaitJobs(const FArrayView<const FJobHandle>& Jobs);
	// Returns true if job is consumed and false if not
	bool TryWaitJob(FJobHandle hJob);
	// Wait for all jobs to complete
	void WaitAllJobs();
	// Returns true if all jobs are consumed and false if not
	bool TryWaitAllJobs();

	// Splits [0, nCount) into chunks and schedules one job per chunk
	FArray<FJobHandle> ScheduleIndexed(int nCount, const std::function<void(int, int)>& Callback, FJobPriority Priority = FJobPriority::MEDIUM);
	// Splits [0, nCount) into chunks of ChunkSize and schedules one job per chunk
	FArray<FJobHandle> ScheduleIndexed(int nCount, int ChunkSize, const std::function<void(int, int)>& Callback, FJobPriority Priority = FJobPriority::MEDIUM);
	// Schedules up to nMaxWorkers jobs (0 all workers, negative all but that many) that share the indices [0, nCount) through an indexer
	FArray<FJobHandle> ScheduleIndexed(int nCount, const std::function<void(FJobIndexer&)>& Callback, int nMaxWorkers = 0, FJobPriority Priority = FJobPriority::MEDIUM);
	// Schedules indexed jobs and waits for all to complete
	void ParallelFor(int nCount, const std::function<void(int, int)>& Callback, FJobPriority Priority = FJobPriority::MEDIUM);
	// Schedules indexed jobs with explicit chunk size and waits for all to complete
	void ParallelFor(int nCount, int ChunkSize, const std::function<void(int, int)>& Callback, FJobPriority Priority = FJobPriority::MEDIUM);
	// Schedules indexer jobs and waits for all to complete
	void ParallelFor(int nCount, const std::function<void(FJobIndexer&)>& Callback, int nMaxWorkers = 0, FJobPriority Priority = FJobPriority::MEDIUM);

	// Schedule a job graph for execution
	void ScheduleGraph(FJobGraph& rGraph);
	// Wait for a job graph to complete
	void WaitGraph(FJobGraph& rGraph);

	// Returns the number of worker threads
	int GetNumThreads() const { return m_Threads.GetNum(); }

private:
	// Returns whether a job is consumed or not
	bool IsConsumed(FJobHandle hJob);
	// Returns next job to process
	FJob* FetchNext();
	// Worker thread function
	static void WorkerThread(FThread*, void*);

private:
	FArray<FJob*> m_JobQueue;
	FArray<LThreadContext> m_Threads;

	FCondition m_JobConsumed;
	FCondition m_JobQueueNotEmpty;
	FMutex m_JobQueueMutex;

	FJobHandle::ValueType m_hNextHandle;

	bool m_bNeedSort;
	bool m_bTerminating;
	bool m_bSingleThread;
};
