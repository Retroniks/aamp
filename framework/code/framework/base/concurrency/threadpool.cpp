// ----------------------------------------------------------------
// File: threadpool.cpp
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#include <functional>
#include <framework/base/system/system.h>
#include <framework/base/io/filestream.h>
#include <framework/base/io/streamutil.h>
#include <framework/base/math/math.h>
#include "threadpool.h"

//#define F_THREADPOOL_DISABLE

// ----------------------------------------------------------------
// Function:	CompareJobs
// Description:	Used for sorting job queue based on priority
// ----------------------------------------------------------------
static bool CompareJobs(FJob* const& pJob0, FJob* const& pJob1, void*)
{
	return pJob0->GetPriority() < pJob1->GetPriority();
}

// ----------------------------------------------------------------
// Class:		FLambdaJob
// Description:	Executes a lambda function as a job
// ----------------------------------------------------------------
class FLambdaJob : public FJob
{
public:
	FLambdaJob(const std::function<void()>& Function) : m_Function(Function)
	{
	}

	void operator() ()
	{
		m_Function();
	}

	std::function<void()> m_Function;
};

// ----------------------------------------------------------------
// Class:		FIndexedJob
// Description:	Executes a lambda function with start and end indices
// ----------------------------------------------------------------
class FIndexedJob : public FJob
{
public:
	FIndexedJob(const std::function<void(int, int)>& Function, int iStart, int iEnd)
		: m_Function(Function)
		, m_iStart(iStart)
		, m_iEnd(iEnd)
	{
	}

	void operator() ()
	{
		m_Function(m_iStart, m_iEnd);
	}

private:
	std::function<void(int, int)> m_Function;
	int m_iStart;
	int m_iEnd;
};

// ----------------------------------------------------------------
// Class:		FIndexerJob
// Description:	Executes a lambda function with an indexer shared by all jobs of the indexed job
// ----------------------------------------------------------------
class FIndexerJob : public FJob
{
public:
	FIndexerJob(const std::function<void(FJobIndexer&)>& Function, const FSharedPtr<std::atomic<int>>& Next, int nCount)
		: m_Function(Function)
		, m_Next(Next)
		, m_nCount(nCount)
	{
	}

	void operator() ()
	{
		FJobIndexer Indexer(m_Next.GetPtr(), m_nCount);
		m_Function(Indexer);
	}

private:
	std::function<void(FJobIndexer&)> m_Function;
	FSharedPtr<std::atomic<int>> m_Next;
	int m_nCount;
};

// ----------------------------------------------------------------
// Function:	WorkerThread
// Description:	N/A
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
		FJob* pJob = pThreadPool->FetchNext();

		if (pJob)
		{
			pThreadContext->m_hRunningJob = pJob->m_hJob;
			pThreadPool->m_JobQueueMutex.Unlock();

			// A job owned by the caller can be freed by it once consumed, so read the owner first
			const bool bDelete = pJob->GetOwner() == FJobOwner::THREAD_POOL;

			// Run job
			(*pJob)();

			pThreadPool->m_JobQueueMutex.Lock();
			pThreadContext->m_hRunningJob.Invalidate();
			pThreadPool->m_JobConsumed.Signal();
			pThreadPool->m_JobQueueMutex.Unlock();

			// Delete
			if (bDelete)
				delete pJob;
		}
	}
}

// ----------------------------------------------------------------
// Function:	FThreadPool
// Description:	N/A
// ----------------------------------------------------------------
FThreadPool::FThreadPool(const char* pName, FThread::LPriority ThreadPriority) : FThreadPool(pName, FSystem::GetInstance().GetInfo().m_nHardwareThreads, ThreadPriority)
{
}

// ----------------------------------------------------------------
// Function:	FThreadPool
// Description:	N/A
// ----------------------------------------------------------------
FThreadPool::FThreadPool(const char* pName, int nWorkerThreads, FThread::LPriority ThreadPriority)
{
#ifdef F_THREADPOOL_DISABLE
	nWorkerThreads = 0;
#endif

	m_bNeedSort = false;
	m_hNextHandle = 0;
	m_bTerminating = false;
	m_bSingleThread = nWorkerThreads <= 0;

	if (!m_bSingleThread)
	{
		m_JobQueue.Reserve(256);
		m_Threads.SetNum(nWorkerThreads);

		for (int i = 0; i < m_Threads.GetNum(); i++)
		{
			char ThreadName[64];
			FStringTools::Format(ThreadName, sizeof(ThreadName), "%s Worker #%i", pName, i);

			m_Threads[i].m_pThreadPool = this;
			m_Threads[i].m_Thread.Reset(new FThread);
			m_Threads[i].m_Thread->Create(ThreadName, WorkerThread, &m_Threads[i], ThreadPriority);
		}
	}
}

// ----------------------------------------------------------------
// Function:	~FThreadPool
// Description:	N/A
// ----------------------------------------------------------------
FThreadPool::~FThreadPool()
{
	m_JobQueueMutex.Lock();

	// Set terminate flag
	m_bTerminating = true;

	// Delete any remaining jobs
	for (int i = m_JobQueue.GetNum(); i--;)
	{
		if (m_JobQueue[i]->GetOwner() == FJobOwner::THREAD_POOL)
			delete m_JobQueue[i];
	}

	m_JobQueue.Clear();
	m_JobQueueMutex.Unlock();

	if (!m_bSingleThread)
	{
		// Wake all worker threads and wait for termination
		m_JobQueueNotEmpty.Broadcast();

		for (int i = 0; i < m_Threads.GetNum(); i++)
			m_Threads[i].m_Thread->Wait();
	}

	m_Threads.Clear();
}

// ----------------------------------------------------------------
// Function:	Schedule
// Description:	N/A
// ----------------------------------------------------------------
FJobHandle FThreadPool::Schedule(FJob* pJob)
{
	F_ASSERT(pJob != nullptr);

	if (m_bSingleThread)
	{
		// Execute intermediately
		(*pJob)();
		if (pJob->GetOwner() == FJobOwner::THREAD_POOL)
			delete pJob;

		return FJobHandle();
	}

	// Acquire mutex
	m_JobQueueMutex.Lock();

	// Assign job handle
	const FJobHandle hJob(m_hNextHandle++);
	pJob->m_hJob = hJob;

	// Only flag for sorting if really needed
	if (!m_bNeedSort && m_JobQueue.GetNum() > 0 && m_JobQueue.GetLast()->m_Priority > pJob->m_Priority)
		m_bNeedSort = true;

	// Add job to queue
	m_JobQueue.PushBack(pJob);
	pJob = nullptr;

	// Signal and unlock
	m_JobQueueNotEmpty.Signal();
	m_JobQueueMutex.Unlock();

	return hJob;
}

// ----------------------------------------------------------------
// Function:	Schedule
// Description:	N/A
// ----------------------------------------------------------------
FJobHandle FThreadPool::Schedule(const std::function<void()>& Lambda, FJobPriority Priority)
{
	FJob* pJob = new FLambdaJob(Lambda);
	pJob->SetPriority(Priority);

	return Schedule(pJob);
}

// ----------------------------------------------------------------
// Function:	WaitJob
// Description:	N/A
// ----------------------------------------------------------------
void FThreadPool::WaitJob(FJobHandle hJob)
{
	if (m_bSingleThread || hJob.IsInvalid())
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
// Description:	N/A
// ----------------------------------------------------------------
void FThreadPool::WaitJobs(const FArrayView<const FJobHandle>& Jobs)
{
	if (m_bSingleThread)
		return;

	// Hold the lock across the whole batch, the condition releases it while blocked so workers still run
	m_JobQueueMutex.Lock();

	for (int i = 0; i < Jobs.GetNum(); i++)
	{
		const FJobHandle hJob = Jobs[i];
		if (hJob.IsInvalid())
			continue;

		while (!IsConsumed(hJob))
		{
			// Wait for a job to be consumed
			m_JobConsumed.Wait(m_JobQueueMutex);
		}
	}

	m_JobQueueMutex.Unlock();
}

// ----------------------------------------------------------------
// Function:	TryWaitJob
// Description:	N/A
// ----------------------------------------------------------------
bool FThreadPool::TryWaitJob(FJobHandle hJob)
{
	if (m_bSingleThread || hJob.IsInvalid())
		return true;

	F_CRITICAL_SECTION_SCOPE(m_JobQueueMutex);
	return IsConsumed(hJob);
}

// ----------------------------------------------------------------
// Function:	WaitAllJobs
// Description:	N/A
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
		for (int i = m_Threads.GetNum(); i--;)
		{
			if (m_Threads[i].m_hRunningJob.IsValid())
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
// Function:	TryWaitAllJobs
// Description:	N/A
// ----------------------------------------------------------------
bool FThreadPool::TryWaitAllJobs()
{
	if (m_bSingleThread)
		return true;

	F_CRITICAL_SECTION_SCOPE(m_JobQueueMutex);

	if (m_JobQueue.IsNonEmpty())
		return false;

	for (int i = m_Threads.GetNum(); i--;)
	{
		if (m_Threads[i].m_hRunningJob.IsValid())
			return false;
	}

	return true;
}

// ----------------------------------------------------------------
// Function:	ScheduleGraph
// Description:	N/A
// ----------------------------------------------------------------
void FThreadPool::ScheduleGraph(FJobGraph& rGraph)
{
	F_CRITICAL_SECTION_SCOPE(rGraph.m_Mutex);

	F_ASSERT(rGraph.m_bScheduled == false);
	F_ASSERT(rGraph.m_nPendingJobs == 0);

	rGraph.Validate();
	rGraph.m_bScheduled = true;
	rGraph.m_pThreadPool = this;

	// Initialize pending dependency counts
	for (int i = 0; i < rGraph.m_Nodes.GetNum(); i++)
	{
		rGraph.m_Nodes[i].m_nPendingDependencies = rGraph.m_Nodes[i].m_Dependencies.GetNum();
		rGraph.m_nPendingJobs++;
	}

	// Schedule all jobs with no dependencies
	for (int i = 0; i < rGraph.m_Nodes.GetNum(); i++)
	{
		rGraph.TryScheduleNode(i);
	}
}

// ----------------------------------------------------------------
// Function:	WaitGraph
// Description:	N/A
// ----------------------------------------------------------------
void FThreadPool::WaitGraph(FJobGraph& rGraph)
{
	F_CRITICAL_SECTION_SCOPE(rGraph.m_Mutex);
	F_ASSERT(rGraph.m_bScheduled == true);

	while (rGraph.m_nPendingJobs > 0)
	{
		rGraph.m_AllComplete.Wait(rGraph.m_Mutex);
	}
}

// ----------------------------------------------------------------
// Function:	ScheduleIndexed
// Description:	Splits [0, nCount) into chunks and schedules one job per chunk
// ----------------------------------------------------------------
FArray<FJobHandle> FThreadPool::ScheduleIndexed(int nCount, const std::function<void(int, int)>& Callback, FJobPriority Priority)
{
	// Calculate chunk size to distribute evenly across worker threads
	const int nThreads = m_bSingleThread ? 1 : m_Threads.GetNum();
	const int ChunkSize = FMath::DivideCeil(nCount, nThreads);
	return ScheduleIndexed(nCount, ChunkSize, Callback, Priority);
}

// ----------------------------------------------------------------
// Function:	ScheduleIndexed
// Description:	Splits [0, nCount) into chunks of ChunkSize and schedules one job per chunk
// ----------------------------------------------------------------
FArray<FJobHandle> FThreadPool::ScheduleIndexed(int nCount, int ChunkSize, const std::function<void(int, int)>& Callback, FJobPriority Priority)
{
	FArray<FJobHandle> Handles;

	if (nCount <= 0)
		return Handles;

	// Clamp chunk size
	if (ChunkSize <= 0)
		ChunkSize = 1;
	else if (ChunkSize > nCount)
		ChunkSize = nCount;

	// Calculate number of chunks
	const int nChunks = FMath::DivideCeil(nCount, ChunkSize);
	Handles.Reserve(nChunks);

	int iStart = 0;
	while (iStart < nCount)
	{
		const int iEnd = FMin(iStart + ChunkSize, nCount);

		FJob* pJob = new FIndexedJob(Callback, iStart, iEnd);
		pJob->SetPriority(Priority);

		const FJobHandle hJob = Schedule(pJob);
		if (hJob.IsValid())
			Handles.PushBack(hJob);

		iStart = iEnd;
	}

	return Handles;
}

// ----------------------------------------------------------------
// Function:	ScheduleIndexed
// Description:	Schedules up to nMaxWorkers jobs that share the indices [0, nCount) through an indexer
// ----------------------------------------------------------------
FArray<FJobHandle> FThreadPool::ScheduleIndexed(int nCount, const std::function<void(FJobIndexer&)>& Callback, int nMaxWorkers, FJobPriority Priority)
{
	FArray<FJobHandle> Handles;

	if (nCount <= 0)
		return Handles;

	// Zero uses all worker threads and a negative count leaves that many unused
	const int nThreads = m_bSingleThread ? 1 : m_Threads.GetNum();
	int nWorkers = nThreads;
	if (nMaxWorkers > 0)
		nWorkers = FMin(nThreads, nMaxWorkers);
	else if (nMaxWorkers < 0)
		nWorkers = FMax(1, nThreads + nMaxWorkers);

	// No more workers than indices
	nWorkers = FMin(nWorkers, nCount);
	Handles.Reserve(nWorkers);

	const FSharedPtr<std::atomic<int>> Next(new std::atomic<int>(0));

	for (int i = 0; i < nWorkers; i++)
	{
		FJob* pJob = new FIndexerJob(Callback, Next, nCount);
		pJob->SetPriority(Priority);

		const FJobHandle hJob = Schedule(pJob);
		if (hJob.IsValid())
			Handles.PushBack(hJob);
	}

	return Handles;
}

// ----------------------------------------------------------------
// Function:	ParallelFor
// Description:	Schedules indexed jobs and waits for all to complete
// ----------------------------------------------------------------
void FThreadPool::ParallelFor(int nCount, const std::function<void(int, int)>& Callback, FJobPriority Priority)
{
	FArray<FJobHandle> Handles = ScheduleIndexed(nCount, Callback, Priority);
	WaitJobs(Handles);
}

// ----------------------------------------------------------------
// Function:	ParallelFor
// Description:	Schedules indexed jobs with explicit chunk size and waits for all to complete
// ----------------------------------------------------------------
void FThreadPool::ParallelFor(int nCount, int ChunkSize, const std::function<void(int, int)>& Callback, FJobPriority Priority)
{
	FArray<FJobHandle> Handles = ScheduleIndexed(nCount, ChunkSize, Callback, Priority);
	WaitJobs(Handles);
}

// ----------------------------------------------------------------
// Function:	ParallelFor
// Description:	Schedules indexer jobs and waits for all to complete
// ----------------------------------------------------------------
void FThreadPool::ParallelFor(int nCount, const std::function<void(FJobIndexer&)>& Callback, int nMaxWorkers, FJobPriority Priority)
{
	FArray<FJobHandle> Handles = ScheduleIndexed(nCount, Callback, nMaxWorkers, Priority);
	WaitJobs(Handles);
}

// ----------------------------------------------------------------
// Function:	IsConsumed
// Description:	N/A
// ----------------------------------------------------------------
bool FThreadPool::IsConsumed(FJobHandle hJob)
{
	// Check job queue
	for (int i = m_JobQueue.GetNum(); i--;)
	{
		if (m_JobQueue[i]->m_hJob == hJob)
			return false;
	}

	// Check worker threads
	for (int i = m_Threads.GetNum(); i--;)
	{
		if (m_Threads[i].m_hRunningJob == hJob)
			return false;
	}

	return true;
}

// ----------------------------------------------------------------
// Function:	FetchNext
// Description:	N/A
// ----------------------------------------------------------------
FJob* FThreadPool::FetchNext()
{
	F_ASSERT(m_JobQueue.IsNonEmpty());

	if (m_bNeedSort)
	{
		m_JobQueue.Sort(CompareJobs, nullptr);
		m_bNeedSort = false;
	}

	return m_JobQueue.PopBack();
}

// ----------------------------------------------------------------
// Class:		FJobGraph::LGraphJobWrapper
// Description:	Wrapper job that notifies graph on completion
// ----------------------------------------------------------------
class FJobGraph::LGraphJobWrapper : public FJob
{
public:
	LGraphJobWrapper(FJobGraph* pGraph, FJob* pInnerJob, int iNode)
		: m_pGraph(pGraph)
		, m_pInnerJob(pInnerJob)
		, m_iNode(iNode)
		, m_bDeleteInnerJob(pInnerJob->GetOwner() == FJobOwner::THREAD_POOL)
	{
	}

	~LGraphJobWrapper()
	{
		if (m_bDeleteInnerJob)
			delete m_pInnerJob;
	}

	void operator() ()
	{
		(*m_pInnerJob)();
		m_pGraph->OnJobComplete(m_iNode);
	}

private:
	FJobGraph* m_pGraph;
	FJob* m_pInnerJob;
	int m_iNode;
	bool m_bDeleteInnerJob;
};

// ----------------------------------------------------------------
// Function:	FJobGraph
// Description:	N/A
// ----------------------------------------------------------------
FJobGraph::FJobGraph()
{
}

// ----------------------------------------------------------------
// Function:	~FJobGraph
// Description:	N/A
// ----------------------------------------------------------------
FJobGraph::~FJobGraph()
{
	Reset();
}

// ----------------------------------------------------------------
// Function:	AddJob
// Description:	N/A
// ----------------------------------------------------------------
FJobNodeHandle FJobGraph::AddJob(const FStaticString& Name, FJob* pJob)
{
	F_ASSERT(m_bScheduled == false);
	F_ASSERT(pJob != nullptr);

	LGraphNode Node;
	Node.m_pJob = pJob;
	Node.m_Name = Name;

	const int iIndex = m_Nodes.PushBack(Node);
	return FJobNodeHandle(iIndex);
}

// ----------------------------------------------------------------
// Function:	AddLambda
// Description:	N/A
// ----------------------------------------------------------------
FJobNodeHandle FJobGraph::AddLambda(const FStaticString& Name, const std::function<void()>& Lambda, FJobPriority Priority)
{
	FJob* pJob = new FLambdaJob(Lambda);
	pJob->SetPriority(Priority);
	return AddJob(Name, pJob);
}

// ----------------------------------------------------------------
// Function:	AddLink
// Description:	N/A
// ----------------------------------------------------------------
void FJobGraph::AddLink(FJobNodeHandle hPredecessor, FJobNodeHandle hSuccessor)
{
	F_ASSERT(m_bScheduled == false);
	F_ASSERT(hPredecessor.IsValid() && hSuccessor.IsValid());
	F_ASSERT(m_Nodes.IsValidIndex(hPredecessor.GetValue()) && m_Nodes.IsValidIndex(hSuccessor.GetValue()));
	F_ASSERT(hPredecessor != hSuccessor);

	LGraphNode& rPredecessor = m_Nodes[hPredecessor.GetValue()];
	LGraphNode& rSuccessor = m_Nodes[hSuccessor.GetValue()];

	rSuccessor.m_Dependencies.PushBack(hPredecessor);
	rPredecessor.m_Dependents.PushBack(hSuccessor);
}

// ----------------------------------------------------------------
// Function:	IsComplete
// Description:	N/A
// ----------------------------------------------------------------
bool FJobGraph::IsComplete() const
{
	F_CRITICAL_SECTION_SCOPE(m_Mutex);
	return m_nPendingJobs == 0;
}

// ----------------------------------------------------------------
// Function:	Reset
// Description:	N/A
// ----------------------------------------------------------------
void FJobGraph::Reset()
{
	m_Mutex.Lock();

	// Delete any unscheduled jobs
	for (int i = 0; i < m_Nodes.GetNum(); i++)
	{
		if (m_Nodes[i].m_pJob && !m_Nodes[i].m_hScheduledJob.IsValid() && m_Nodes[i].m_pJob->GetOwner() == FJobOwner::THREAD_POOL)
		{
			delete m_Nodes[i].m_pJob;
		}
	}

	m_Nodes.Clear();
	m_pThreadPool = nullptr;
	m_nPendingJobs = 0;
	m_bScheduled = false;

	m_Mutex.Unlock();
}

// ----------------------------------------------------------------
// Function:	WriteDGML
// Description:	Write the graph to a DGML file for visualization
// ----------------------------------------------------------------
bool FJobGraph::WriteDGML(const FString& Filename) const
{
	FFileWriter FileWriter(Filename);
	if (!FileWriter.IsReady())
		return false;

	FStreamUtil::WriteLine(FileWriter, "<?xml version=\"1.0\" encoding=\"utf-8\"?>");
	FStreamUtil::WriteLine(FileWriter, "<DirectedGraph xmlns=\"http://schemas.microsoft.com/vs/2009/dgml\">");
	FStreamUtil::WriteLine(FileWriter, "\t<Nodes>");

	// Write nodes
	for (int i = 0; i < m_Nodes.GetNum(); i++)
	{
		FStreamUtil::WriteLine(FileWriter, FStringFormat("\t\t<Node Id=\"node%d\" Label=\"%s\"/>", i, m_Nodes[i].m_Name.GetPtr()));
	}

	FStreamUtil::WriteLine(FileWriter, "\t</Nodes>");
	FStreamUtil::WriteLine(FileWriter, "\t<Links>");

	// Write links (dependencies)
	for (int i = 0; i < m_Nodes.GetNum(); i++)
	{
		const LGraphNode& rNode = m_Nodes[i];
		for (int j = 0; j < rNode.m_Dependencies.GetNum(); j++)
		{
			const int iDep = rNode.m_Dependencies[j].GetValue();
			FStreamUtil::WriteLine(FileWriter, FStringFormat("\t\t<Link Source=\"node%d\" Target=\"node%d\"/>", iDep, i));
		}
	}

	FStreamUtil::WriteLine(FileWriter, "\t</Links>");
	FStreamUtil::WriteLine(FileWriter, "</DirectedGraph>");

	return true;
}

// ----------------------------------------------------------------
// Function:	OnJobComplete
// Description:	N/A
// ----------------------------------------------------------------
void FJobGraph::OnJobComplete(int iNode)
{
	F_CRITICAL_SECTION_SCOPE(m_Mutex);

	LGraphNode& rNode = m_Nodes[iNode];
	rNode.m_bCompleted = true;
	m_nPendingJobs--;

	// Schedule any dependent jobs that are now ready
	for (int i = 0; i < rNode.m_Dependents.GetNum(); i++)
	{
		const int iDependentIndex = rNode.m_Dependents[i].GetValue();
		LGraphNode& rDependent = m_Nodes[iDependentIndex];
		rDependent.m_nPendingDependencies--;
		TryScheduleNode(iDependentIndex);
	}

	if (m_nPendingJobs == 0)
		m_AllComplete.Signal();
}

// ----------------------------------------------------------------
// Function:	TryScheduleNode
// Description:	N/A
// ----------------------------------------------------------------
void FJobGraph::TryScheduleNode(int iNode)
{
	LGraphNode& rNode = m_Nodes[iNode];

	if (rNode.m_nPendingDependencies == 0 && !rNode.m_hScheduledJob.IsValid() && !rNode.m_bCompleted)
	{
		// Wrap the job to get completion notification
		LGraphJobWrapper* pWrapper = new LGraphJobWrapper(this, rNode.m_pJob, iNode);
		pWrapper->SetPriority(rNode.m_pJob->GetPriority());
		rNode.m_hScheduledJob = m_pThreadPool->Schedule(pWrapper);
	}
}

// ----------------------------------------------------------------
// Function:	Validate
// Description:	Validates graph integrity - checks for cycles, duplicate
//				links and other issues that could cause deadlocks
// ----------------------------------------------------------------
void FJobGraph::Validate() const
{
#ifdef F_DEBUG
	const int nNodes = m_Nodes.GetNum();

	// Check each node
	for (int iNode = 0; iNode < nNodes; iNode++)
	{
		const LGraphNode& rNode = m_Nodes[iNode];

		// Check for duplicate dependencies
		for (int i = 0; i < rNode.m_Dependencies.GetNum(); i++)
		{
			const FJobNodeHandle hDep = rNode.m_Dependencies[i];
			F_ASSERT_MSG(hDep.IsValid() && m_Nodes.IsValidIndex(hDep.GetValue()), "Invalid dependency handle");

			for (int j = i + 1; j < rNode.m_Dependencies.GetNum(); j++)
			{
				F_ASSERT_MSG(rNode.m_Dependencies[j] != hDep, "Duplicate dependency in job graph");
			}
		}
	}

	// Check for cycles using DFS with coloring
	// 0 = unvisited, 1 = visiting (in current path), 2 = visited (complete)
	FArrayInplace<int, 64> Colors;
	Colors.SetNum(nNodes, 0);

	for (int iStart = 0; iStart < nNodes; iStart++)
	{
		if (Colors[iStart] != 0)
			continue;

		// Iterative DFS using stack of (node, dependency index)
		FArrayInplace<int, 64> NodeStack;
		FArrayInplace<int, 64> IndexStack;
		NodeStack.PushBack(iStart);
		IndexStack.PushBack(0);
		Colors[iStart] = 1;

		while (NodeStack.IsNonEmpty())
		{
			const int iCurrent = NodeStack.GetLast();
			const int iDepIndex = IndexStack.GetLast();
			const LGraphNode& rCurrent = m_Nodes[iCurrent];

			if (iDepIndex < rCurrent.m_Dependencies.GetNum())
			{
				// Process next dependency
				IndexStack.GetLast()++;
				const int iDep = rCurrent.m_Dependencies[iDepIndex].GetValue();

				F_ASSERT_MSG(Colors[iDep] != 1, "Cycle detected in job graph - would cause deadlock");

				if (Colors[iDep] == 0)
				{
					// Unvisited - push onto stack
					Colors[iDep] = 1;
					NodeStack.PushBack(iDep);
					IndexStack.PushBack(0);
				}
			}
			else
			{
				// All dependencies processed - mark as complete
				Colors[iCurrent] = 2;
				NodeStack.PopBack();
				IndexStack.PopBack();
			}
		}
	}
#endif
}
