// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// File: threadpool.h
//
// Copyright (C) Markus Buretorp
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

#ifndef FRAMEWORK_THREADPOOL
#define FRAMEWORK_THREADPOOL

#include <framework/base/array.h>
#include <framework/base/function.h>

namespace NFramework
{
	enum
	{
		CONC_INVALID_JOB = -1
	};

	enum EConcPriority
	{
		CONC_PRIORITY_LOWEST,
		CONC_PRIORITY_LOW,
		CONC_PRIORITY_MED,
		CONC_PRIORITY_HIGH,
		CONC_PRIORITY_HIGHEST,
	};

	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	// Class:		CThreadPool
	// Description: N/A
	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	class CThreadPool
	{
		typedef TFunction0<void> ThreadFuncT;

		struct SJob
		{
			ThreadFuncT* m_pFunc;
			int32 m_Priority;
		};

	public:
		CThreadPool(int nWorkerThreads);
		~CThreadPool();

		// Adds a new job
		int AddJob(ThreadFuncT &Func, EConcPriority Prio = CONC_PRIORITY_MED);
		// Wait for job to complete
		bool WaitJob(int hJob);

	private:
		bool m_bSingleThread;
		TArrayPOD<SJob> m_Jobs;
		TFixedArray<int> m_hThreads;
	};
}

#endif
