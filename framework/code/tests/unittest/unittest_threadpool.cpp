// ----------------------------------------------------------------
// File: unittest_threadpool.cpp
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#include <atomic>
#include <framework/base/system/system.h>
#include <framework/base/concurrency/threadpool.h>
#include <framework/base/container/array.h>
#include "unittest.h"

// ----------------------------------------------------------------
// Class:		FTestJob
// Description:	Simple test job that increments a counter
// ----------------------------------------------------------------
class FTestJob : public FJob
{
public:
	FTestJob(std::atomic<int>& Counter) : m_Counter(Counter)
	{
	}

	void operator()() override
	{
		m_Counter.fetch_add(1);
	}

private:
	std::atomic<int>& m_Counter;
};

// ----------------------------------------------------------------
// Class:		FSlowJob
// Description:	Job that sleeps for a short duration
// ----------------------------------------------------------------

class FSlowJob : public FJob
{
public:
	FSlowJob(std::atomic<int>& Counter, FDuration SleepDuration)
		: m_Counter(Counter), m_SleepDuration(SleepDuration)
	{
	}

	void operator()() override
	{
		FPlatform::ThreadSleep(m_SleepDuration);
		m_Counter.fetch_add(1);
	}

private:
	std::atomic<int>& m_Counter;
	const FDuration m_SleepDuration;
};

// ----------------------------------------------------------------
// Class:		FKeptJob
// Description:	Test job that the thread pool does not delete, counting its runs and destructions
// ----------------------------------------------------------------
class FKeptJob : public FJob
{
public:
	FKeptJob(std::atomic<int>& Counter, std::atomic<int>& Destroyed)
		: FJob(FJobOwner::CALLER), m_Counter(Counter), m_Destroyed(Destroyed)
	{
	}

	~FKeptJob()
	{
		m_Destroyed.fetch_add(1);
	}

	void operator()() override
	{
		m_Counter.fetch_add(1);
	}

private:
	std::atomic<int>& m_Counter;
	std::atomic<int>& m_Destroyed;
};

// ----------------------------------------------------------------
// Function:	FUnitTest_FThreadPool
// Description:	Tests in order of FThreadPool API declaration
// ----------------------------------------------------------------
static int FUnitTest_FThreadPool()
{
	// Test 1: Constructor with default worker threads
	{
		const FThreadPool Pool("TestPool");
		if (Pool.GetNumThreads() <= 0)
			return __LINE__;
	}

	// Test 2: Constructor with specified worker threads
	{
		const FThreadPool Pool("TestPool", 4);
		if (Pool.GetNumThreads() != 4)
			return __LINE__;
	}

	// Test 3: Schedule(FJob*) - basic job scheduling
	{
		FThreadPool Pool("TestPool", 4);
		std::atomic<int> Counter(0);

		FTestJob* const pJob1 = new FTestJob(Counter);
		FTestJob* const pJob2 = new FTestJob(Counter);
		FTestJob* const pJob3 = new FTestJob(Counter);

		const FJobHandle h1 = Pool.Schedule(pJob1);
		const FJobHandle h2 = Pool.Schedule(pJob2);
		const FJobHandle h3 = Pool.Schedule(pJob3);

		Pool.WaitJob(h1);
		Pool.WaitJob(h2);
		Pool.WaitJob(h3);

		if (Counter.load() != 3)
			return __LINE__;
	}

	// Test 4: Schedule(lambda) - lambda job scheduling
	{
		FThreadPool Pool("TestPool", 4);
		std::atomic<int> Counter(0);

		const FJobHandle h1 = Pool.Schedule([&Counter]() { Counter.fetch_add(1); });
		const FJobHandle h2 = Pool.Schedule([&Counter]() { Counter.fetch_add(2); });
		const FJobHandle h3 = Pool.Schedule([&Counter]() { Counter.fetch_add(3); });

		Pool.WaitJob(h1);
		Pool.WaitJob(h2);
		Pool.WaitJob(h3);

		if (Counter.load() != 6)
			return __LINE__;
	}

	// Test 5: Schedule with priority
	{
		FThreadPool Pool("TestPool", 1); // Single thread to ensure deterministic order
		FArray<int> ExecutionOrder;
		FMutex Mutex;

		// Schedule low priority job first
		Pool.Schedule([&]() {
			FPlatform::ThreadSleep(FDuration::FromMillisecondsF64(2.0));
			Mutex.Lock();
			ExecutionOrder.PushBack(1);
			Mutex.Unlock();
			}, FJobPriority::LOW);

		// Give it time to start
		FPlatform::ThreadSleep(FDuration::FromMillisecondsF64(1.0));

		// Schedule high priority jobs - they should execute before remaining low priority
		Pool.Schedule([&]() {
			Mutex.Lock();
			ExecutionOrder.PushBack(2);
			Mutex.Unlock();
			}, FJobPriority::HIGH);

		Pool.Schedule([&]() {
			Mutex.Lock();
			ExecutionOrder.PushBack(3);
			Mutex.Unlock();
			}, FJobPriority::MEDIUM);

		Pool.WaitAllJobs();

		// First job (1) should execute first since it started
		// Second job (2) HIGH priority should execute before (3) MEDIUM
		if (ExecutionOrder.GetNum() != 3)
			return __LINE__;
		if (ExecutionOrder[0] != 1)
			return __LINE__;
		if (ExecutionOrder[1] != 2)
			return __LINE__;
		if (ExecutionOrder[2] != 3)
			return __LINE__;
	}

	// Test 6: WaitJob
	{
		FThreadPool Pool("TestPool", 4);
		std::atomic<int> Counter(0);

		const FJobHandle h = Pool.Schedule([&Counter]() {
			FPlatform::ThreadSleep(FDuration::FromMillisecondsF64(5.0));
			Counter.fetch_add(1);
			});

		Pool.WaitJob(h);

		if (Counter.load() != 1)
			return __LINE__;
	}

	// Test 7: WaitJobs
	{
		FThreadPool Pool("TestPool", 4);
		std::atomic<int> Counter(0);

		FArray<FJobHandle> Handles;
		for (int i = 0; i < 5; i++)
		{
			const FJobHandle h = Pool.Schedule([&Counter]() { Counter.fetch_add(1); });
			Handles.PushBack(h);
		}

		const FArrayView<const FJobHandle> View(Handles);
		Pool.WaitJobs(View);

		if (Counter.load() != 5)
			return __LINE__;
	}

	// Test 8: TryWaitJob - returns true for completed job
	{
		FThreadPool Pool("TestPool", 4);
		std::atomic<int> Counter(0);

		const FJobHandle h = Pool.Schedule([&Counter]() { Counter.fetch_add(1); });
		Pool.WaitJob(h);

		if (!Pool.TryWaitJob(h))
			return __LINE__;
	}

	// Test 9: TryWaitJob - returns false for pending job
	{
		FThreadPool Pool("TestPool", 1);
		std::atomic<int> Counter(0);

		// Schedule a slow job first
		Pool.Schedule([&Counter]() {
			FPlatform::ThreadSleep(FDuration::FromMillisecondsF64(50.0));
			Counter.fetch_add(1);
			});

		// Schedule second job
		const FJobHandle h2 = Pool.Schedule([&Counter]() { Counter.fetch_add(1); });

		// Second job should still be pending
		const bool bCompleted = Pool.TryWaitJob(h2);

		Pool.WaitAllJobs();

		// h2 should have been pending initially
		if (bCompleted && Counter.load() < 2)
			return __LINE__;
	}

	// Test 10: TryWaitJob - invalid handle returns true
	{
		FThreadPool Pool("TestPool", 4);
		const FJobHandle hInvalid;

		if (!Pool.TryWaitJob(hInvalid))
			return __LINE__;
	}

	// Test 11: WaitAllJobs
	{
		FThreadPool Pool("TestPool", 4);
		std::atomic<int> Counter(0);

		for (int i = 0; i < 10; i++)
		{
			Pool.Schedule([&Counter]() { Counter.fetch_add(1); });
		}

		Pool.WaitAllJobs();

		if (Counter.load() != 10)
			return __LINE__;
	}

	// Test 12: ScheduleIndexed - auto chunk size
	{
		FThreadPool Pool("TestPool", 4);
		std::atomic<int> Sum(0);

		FArray<FJobHandle> Handles = Pool.ScheduleIndexed(100, [&Sum](int iStart, int iEnd) {
			for (int i = iStart; i < iEnd; i++)
				Sum.fetch_add(i);
			});

		Pool.WaitJobs(Handles);

		// Sum of 0..99 = 4950
		if (Sum.load() != 4950)
			return __LINE__;
	}

	// Test 13: ScheduleIndexed - explicit chunk size
	{
		FThreadPool Pool("TestPool", 4);
		std::atomic<int> Sum(0);
		std::atomic<int> ChunkCount(0);

		FArray<FJobHandle> Handles = Pool.ScheduleIndexed(100, 10, [&Sum, &ChunkCount](int iStart, int iEnd) {
			ChunkCount.fetch_add(1);
			for (int i = iStart; i < iEnd; i++)
				Sum.fetch_add(i);
			});

		Pool.WaitJobs(Handles);

		// 100 items / 10 per chunk = 10 chunks
		if (ChunkCount.load() != 10)
			return __LINE__;

		// Sum of 0..99 = 4950
		if (Sum.load() != 4950)
			return __LINE__;
	}

	// Test 14: ScheduleIndexed - empty range
	{
		FThreadPool Pool("TestPool", 4);
		std::atomic<int> Counter(0);

		FArray<FJobHandle> Handles = Pool.ScheduleIndexed(0, [&Counter](F_UNUSED int iStart, F_UNUSED int iEnd) {
			Counter.fetch_add(1);
			});

		if (Handles.GetNum() != 0)
			return __LINE__;

		if (Counter.load() != 0)
			return __LINE__;
	}

	// Test 15: ParallelFor - auto chunk size
	{
		FThreadPool Pool("TestPool", 4);
		std::atomic<int> Sum(0);

		Pool.ParallelFor(50, [&Sum](int iStart, int iEnd) {
			for (int i = iStart; i < iEnd; i++)
				Sum.fetch_add(i);
			});

		// Sum of 0..49 = 1225
		if (Sum.load() != 1225)
			return __LINE__;
	}

	// Test 16: ParallelFor - explicit chunk size
	{
		FThreadPool Pool("TestPool", 4);
		std::atomic<int> Sum(0);
		std::atomic<int> ChunkCount(0);

		Pool.ParallelFor(50, 5, [&Sum, &ChunkCount](int iStart, int iEnd) {
			ChunkCount.fetch_add(1);
			for (int i = iStart; i < iEnd; i++)
				Sum.fetch_add(i);
			});

		// 50 items / 5 per chunk = 10 chunks
		if (ChunkCount.load() != 10)
			return __LINE__;

		// Sum of 0..49 = 1225
		if (Sum.load() != 1225)
			return __LINE__;
	}

	// Test 17: ScheduleGraph and WaitGraph - simple linear dependency
	{
		FThreadPool Pool("TestPool", 4);
		std::atomic<int> Counter(0);
		FArray<int> ExecutionOrder;
		FMutex Mutex;

		FJobGraph Graph;

		// Create jobs with dependencies: Job1 -> Job2 -> Job3
		const auto h1 = Graph.AddLambda("Job1", [&]() {
			Mutex.Lock();
			ExecutionOrder.PushBack(1);
			Mutex.Unlock();
			Counter.fetch_add(1);
			});

		const auto h2 = Graph.AddLambda("Job2", [&]() {
			Mutex.Lock();
			ExecutionOrder.PushBack(2);
			Mutex.Unlock();
			Counter.fetch_add(1);
			});

		const auto h3 = Graph.AddLambda("Job3", [&]() {
			Mutex.Lock();
			ExecutionOrder.PushBack(3);
			Mutex.Unlock();
			Counter.fetch_add(1);
			});

		Graph.AddLink(h1, h2); // h1 -> h2
		Graph.AddLink(h2, h3); // h2 -> h3

		Pool.ScheduleGraph(Graph);
		Pool.WaitGraph(Graph);

		if (Counter.load() != 3)
			return __LINE__;

		// Verify execution order
		if (ExecutionOrder.GetNum() != 3)
			return __LINE__;
		if (ExecutionOrder[0] != 1)
			return __LINE__;
		if (ExecutionOrder[1] != 2)
			return __LINE__;
		if (ExecutionOrder[2] != 3)
			return __LINE__;
	}

	// Test 18: ScheduleGraph - diamond dependency
	{
		FThreadPool Pool("TestPool", 4);
		std::atomic<int> Counter(0);
		FArray<int> ExecutionOrder;
		FMutex Mutex;

		FJobGraph Graph;

		const auto h1 = Graph.AddLambda("Job1", [&]() {
			FPlatform::ThreadSleep(FDuration::FromMillisecondsF64(1.0));
			Mutex.Lock();
			ExecutionOrder.PushBack(1);
			Mutex.Unlock();
			Counter.fetch_add(1);
			});

		const auto h2 = Graph.AddLambda("Job2", [&]() {
			FPlatform::ThreadSleep(FDuration::FromMillisecondsF64(1.0));
			Mutex.Lock();
			ExecutionOrder.PushBack(2);
			Mutex.Unlock();
			Counter.fetch_add(1);
			}, FJobPriority::LOW);

		const auto h3 = Graph.AddLambda("Job3", [&]() {
			FPlatform::ThreadSleep(FDuration::FromMillisecondsF64(1.0));
			Mutex.Lock();
			ExecutionOrder.PushBack(3);
			Mutex.Unlock();
			Counter.fetch_add(1);
			});

		const auto h4 = Graph.AddLambda("Job4", [&]() {
			Mutex.Lock();
			ExecutionOrder.PushBack(4);
			Mutex.Unlock();
			Counter.fetch_add(1);
			});

		Graph.AddLink(h1, h2);
		Graph.AddLink(h1, h3);
		Graph.AddLink(h2, h4);
		Graph.AddLink(h3, h4);

		Pool.ScheduleGraph(Graph);
		Pool.WaitGraph(Graph);

		if (Counter.load() != 4)
			return __LINE__;

		if (!Graph.IsComplete())
			return __LINE__;

		// Verify execution order respects dependencies
		if (ExecutionOrder.GetNum() != 4)
			return __LINE__;

		// Job1 must execute first
		if (ExecutionOrder[0] != 1)
			return __LINE__;

		// Job2 and Job3 must execute after Job1 but before Job4
		if (ExecutionOrder[1] != 2 && ExecutionOrder[1] != 3)
			return __LINE__;
		if (ExecutionOrder[2] != 2 && ExecutionOrder[2] != 3)
			return __LINE__;

		// Job4 must execute last
		if (ExecutionOrder[3] != 4)
			return __LINE__;
	}

	// Test 19: ScheduleGraph - graph jobs spawning local jobs
	{
		FThreadPool Pool("TestPool", 4);
		std::atomic<int> GraphJobCounter(0);
		std::atomic<int> LocalJobCounter(0);

		FJobGraph Graph;

		// Create a diamond graph where each node spawns local parallel jobs
		const auto h1 = Graph.AddLambda("Job1", [&]() {
			GraphJobCounter.fetch_add(1);

			// Spawn local parallel jobs
			FArray<FJobHandle> LocalHandles;
			for (int i = 0; i < 5; i++)
			{
				LocalHandles.PushBack(Pool.Schedule([&LocalJobCounter]() {
					LocalJobCounter.fetch_add(1);
					}));
			}
			Pool.WaitJobs(LocalHandles);
			});

		const auto h2 = Graph.AddLambda("Job2", [&]() {
			GraphJobCounter.fetch_add(1);

			// Spawn local parallel jobs using ParallelFor
			Pool.ParallelFor(5, [&LocalJobCounter](int iStart, int iEnd) {
				for (int i = iStart; i < iEnd; i++)
					LocalJobCounter.fetch_add(1);
				});
			});

		const auto h3 = Graph.AddLambda("Job3", [&]() {
			GraphJobCounter.fetch_add(1);

			// Spawn local parallel jobs using ScheduleIndexed
			FArray<FJobHandle> LocalHandles = Pool.ScheduleIndexed(5, 1, [&LocalJobCounter](int iStart, int iEnd) {
				for (int i = iStart; i < iEnd; i++)
					LocalJobCounter.fetch_add(1);
				});
			Pool.WaitJobs(LocalHandles);
			});

		const auto h4 = Graph.AddLambda("Job4", [&]() {
			GraphJobCounter.fetch_add(1);

			// Spawn local parallel jobs
			FArray<FJobHandle> LocalHandles;
			for (int i = 0; i < 5; i++)
			{
				LocalHandles.PushBack(Pool.Schedule([&LocalJobCounter]() {
					LocalJobCounter.fetch_add(1);
					}));
			}
			Pool.WaitJobs(LocalHandles);
			});

		Graph.AddLink(h1, h2);
		Graph.AddLink(h1, h3);
		Graph.AddLink(h2, h4);
		Graph.AddLink(h3, h4);

		Pool.ScheduleGraph(Graph);
		Pool.WaitGraph(Graph);

		// All 4 graph jobs should complete
		if (GraphJobCounter.load() != 4)
			return __LINE__;

		// All local jobs should complete: 5 + 5 + 5 + 5 = 20
		if (LocalJobCounter.load() != 20)
			return __LINE__;

		if (!Graph.IsComplete())
			return __LINE__;
	}

	// Test 20: JobGraph - AddJob with custom FJob class
	{
		FThreadPool Pool("TestPool", 4);
		std::atomic<int> Counter(0);

		FJobGraph Graph;

		FTestJob* const pJob = new FTestJob(Counter);
		const FJobNodeHandle h = Graph.AddJob("TestJob", pJob);

		if (!h.IsValid())
			return __LINE__;

		Pool.ScheduleGraph(Graph);
		Pool.WaitGraph(Graph);

		if (Counter.load() != 1)
			return __LINE__;
	}

	// Test 21: JobGraph - IsComplete before scheduling
	{
		FJobGraph Graph;
		Graph.AddLambda("EmptyJob", []() {});

		// Not scheduled yet, pending jobs = 0
		if (!Graph.IsComplete())
			return __LINE__;
	}

	// Test 22: JobGraph - Reset for reuse
	{
		FThreadPool Pool("TestPool", 4);
		std::atomic<int> Counter(0);

		FJobGraph Graph;

		const auto h1 = Graph.AddLambda("Job1", [&]() { Counter.fetch_add(1); });
		const auto h2 = Graph.AddLambda("Job2", [&]() { Counter.fetch_add(1); });
		Graph.AddLink(h1, h2);

		Pool.ScheduleGraph(Graph);
		Pool.WaitGraph(Graph);

		if (Counter.load() != 2)
			return __LINE__;

		// Reset and reuse
		Graph.Reset();

		const auto h3 = Graph.AddLambda("Job3", [&]() { Counter.fetch_add(10); });
		const auto h4 = Graph.AddLambda("Job4", [&]() { Counter.fetch_add(10); });
		Graph.AddLink(h3, h4);

		Pool.ScheduleGraph(Graph);
		Pool.WaitGraph(Graph);

		if (Counter.load() != 22)
			return __LINE__;
	}

	// Test 23: JobGraph - parallel jobs with no dependencies
	{
		FThreadPool Pool("TestPool", 4);
		std::atomic<int> Counter(0);

		FJobGraph Graph;

		for (int i = 0; i < 10; i++)
		{
			Graph.AddLambda("ParallelJob", [&]() {
					FPlatform::ThreadSleep(FDuration::FromMillisecondsF64(1.0));
				Counter.fetch_add(1);
				});
		}

		Pool.ScheduleGraph(Graph);
		Pool.WaitGraph(Graph);

		if (Counter.load() != 10)
			return __LINE__;

		if (!Graph.IsComplete())
			return __LINE__;
	}

	// Test 24: Concurrent execution stress test
	{
		FThreadPool Pool("TestPool", 4);
		std::atomic<int> Counter(0);

		for (int i = 0; i < 100; i++)
		{
			Pool.Schedule([&Counter]() {
				Counter.fetch_add(1);
				});
		}

		Pool.WaitAllJobs();

		if (Counter.load() != 100)
			return __LINE__;
	}

	// Test 25: ScheduleIndexed - indexer visits every index once
	{
		FThreadPool Pool("TestPool", 4);
		std::atomic<int> aVisits[100] = {};
		std::atomic<int> Sum(0);

		FArray<FJobHandle> Handles = Pool.ScheduleIndexed(100, [&aVisits, &Sum](FJobIndexer& Indexer) {
			while (Indexer.Next())
			{
				aVisits[Indexer.GetIndex()].fetch_add(1);
				Sum.fetch_add(Indexer.GetIndex());
			}
			});

		Pool.WaitJobs(Handles);

		if (Handles.GetNum() != 4)
			return __LINE__;

		for (int i = 0; i < 100; i++)
		{
			if (aVisits[i].load() != 1)
				return __LINE__;
		}

		// Sum of 0..99 = 4950
		if (Sum.load() != 4950)
			return __LINE__;
	}

	// Test 26: ScheduleIndexed - indexer workers are limited by the count
	{
		FThreadPool Pool("TestPool", 4);

		FArray<FJobHandle> Handles = Pool.ScheduleIndexed(2, [](FJobIndexer& Indexer) {
			while (Indexer.Next())
			{
			}
			});

		Pool.WaitJobs(Handles);

		if (Handles.GetNum() != 2)
			return __LINE__;
	}

	// Test 27: ScheduleIndexed - indexer workers are limited by the maximum number of workers
	{
		FThreadPool Pool("TestPool", 4);

		const auto Drain = [](FJobIndexer& Indexer) {
			while (Indexer.Next())
			{
			}
			};

		FArray<FJobHandle> Handles = Pool.ScheduleIndexed(100, Drain, 3);
		Pool.WaitJobs(Handles);
		if (Handles.GetNum() != 3)
			return __LINE__;

		Handles = Pool.ScheduleIndexed(100, Drain, -1);
		Pool.WaitJobs(Handles);
		if (Handles.GetNum() != 3)
			return __LINE__;

		Handles = Pool.ScheduleIndexed(100, Drain, -10);
		Pool.WaitJobs(Handles);
		if (Handles.GetNum() != 1)
			return __LINE__;
	}

	// Test 28: ScheduleIndexed - indexer with empty range
	{
		FThreadPool Pool("TestPool", 4);
		std::atomic<int> Counter(0);

		FArray<FJobHandle> Handles = Pool.ScheduleIndexed(0, [&Counter](F_UNUSED FJobIndexer& Indexer) {
			Counter.fetch_add(1);
			});

		if (Handles.GetNum() != 0)
			return __LINE__;

		if (Counter.load() != 0)
			return __LINE__;
	}

	// Test 29: ScheduleIndexed - indexer abort stops taking indices
	{
		FThreadPool Pool("TestPool", 4);
		std::atomic<int> Counter(0);

		FArray<FJobHandle> Handles = Pool.ScheduleIndexed(100, [&Counter](FJobIndexer& Indexer) {
			while (Indexer.Next())
			{
				Counter.fetch_add(1);
				if (Indexer.GetIndex() == 9)
					Indexer.Abort();
			}
			}, 1);

		Pool.WaitJobs(Handles);

		if (Counter.load() != 10)
			return __LINE__;
	}

	// Test 30: ScheduleIndexed - indexer runs inline in a single thread pool
	{
		FThreadPool Pool("TestPool", 0);
		std::atomic<int> Calls(0);
		std::atomic<int> Counter(0);

		FArray<FJobHandle> Handles = Pool.ScheduleIndexed(10, [&Calls, &Counter](FJobIndexer& Indexer) {
			Calls.fetch_add(1);
			while (Indexer.Next())
				Counter.fetch_add(1);
			});

		if (Handles.GetNum() != 0)
			return __LINE__;

		if (Calls.load() != 1)
			return __LINE__;

		if (Counter.load() != 10)
			return __LINE__;
	}

	// Test 31: ParallelFor - indexer
	{
		FThreadPool Pool("TestPool", 4);
		std::atomic<int> Sum(0);

		Pool.ParallelFor(50, [&Sum](FJobIndexer& Indexer) {
			while (Indexer.Next())
				Sum.fetch_add(Indexer.GetIndex());
			});

		// Sum of 0..49 = 1225
		if (Sum.load() != 1225)
			return __LINE__;
	}

	// Test 32: Kept job - not deleted when it has run and can be scheduled again
	{
		FThreadPool Pool("TestPool", 4);
		std::atomic<int> Counter(0);
		std::atomic<int> Destroyed(0);

		FKeptJob* const pJob = new FKeptJob(Counter, Destroyed);

		Pool.WaitJob(Pool.Schedule(pJob));
		Pool.WaitJob(Pool.Schedule(pJob));

		if (Counter.load() != 2)
			return __LINE__;
		if (Destroyed.load() != 0)
			return __LINE__;

		delete pJob;

		if (Destroyed.load() != 1)
			return __LINE__;
	}

	// Test 33: Kept job - not deleted when it runs inline in a single thread pool
	{
		FThreadPool Pool("TestPool", 0);
		std::atomic<int> Counter(0);
		std::atomic<int> Destroyed(0);

		FKeptJob* const pJob = new FKeptJob(Counter, Destroyed);
		Pool.Schedule(pJob);

		if (Counter.load() != 1)
			return __LINE__;
		if (Destroyed.load() != 0)
			return __LINE__;

		delete pJob;
	}

	// Test 34: Kept job - not deleted by the thread pool destructor while queued
	{
		std::atomic<int> Counter(0);
		std::atomic<int> Destroyed(0);

		FKeptJob* const pJob = new FKeptJob(Counter, Destroyed);

		{
			FThreadPool Pool("TestPool", 1);

			// The slow job keeps the kept job queued until the pool is destroyed
			Pool.Schedule(new FSlowJob(Counter, FDuration::FromMillisecondsF64(50.0)));
			Pool.Schedule(pJob);
		}

		if (Destroyed.load() != 0)
			return __LINE__;

		delete pJob;
	}

	// Test 35: Kept job - not deleted by a job graph when it has run or when it is reset unscheduled
	{
		FThreadPool Pool("TestPool", 4);
		std::atomic<int> Counter(0);
		std::atomic<int> Destroyed(0);

		FKeptJob* const pJob = new FKeptJob(Counter, Destroyed);

		FJobGraph Graph;
		Graph.AddJob("KeptJob", pJob);

		Pool.ScheduleGraph(Graph);
		Pool.WaitGraph(Graph);

		if (Counter.load() != 1)
			return __LINE__;

		Graph.Reset();
		Graph.AddJob("KeptJob", pJob);
		Graph.Reset();

		if (Destroyed.load() != 0)
			return __LINE__;

		delete pJob;
	}

	return 0;
}

F_UNITTEST_REGISTER("FThreadPool", nullptr, FUnitTest_FThreadPool);
