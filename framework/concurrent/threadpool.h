// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// File: threadpool.h
//
// Copyright (C) Markus Buretorp
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

#ifndef FRAMEWORK_THREADPOOL
#define FRAMEWORK_THREADPOOL

#include <framework/base/array.h>
#include <framework/base/system.h>
#include <framework/base/function.h>

namespace NFramework
{
	enum
	{
		CONC_INVALID_JOB = -1,
		CONC_MAX_DEPENDENCIES = 2,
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
	// Class:		CThreadPoolJob
	// Description: N/A
	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	class CThreadPoolJob : public TFunction0<void>
	{
	};

	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	// Class:		CThreadPool
	// Description: N/A
	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	class CThreadPool
	{
		typedef TFunction0<void> ThreadFuncT;

		friend void WorkerThread(void *);

		struct SJob
		{
			int32 			m_Priority;
			int32			m_hJob;
			CThreadPoolJob*	m_pFunc;
		};

		struct SThreadContext
		{
			SThreadContext() : m_hRunningJob(CONC_INVALID_JOB) { }

			int32			m_hRunningJob;
			int16			m_iThread;
			FThreadHandle			m_hThread;
			CThreadPool*	m_pThreadPool;
		};

	public:
		CThreadPool(int nWorkerThreads);
		~CThreadPool();

		// Adds a new job and returns a handle to it
		int32 AddJob(CThreadPoolJob *, EConcPriority Priority = CONC_PRIORITY_MED);
		// Returns true if job is done
		bool IsJobDone(int32 hJob);
		// Wait for job to complete
		void WaitJob(int32 hJob);
		// Wait for all jobs to complete
		void WaitAllJobs();

	private:
		static void WorkerThread(void*);

	private:
		bool m_bTerminating;
		bool m_bSingleThread;

		int32 m_hNextHandle;
		FThreadHandle m_hMainThread;

		CCond m_Cond;
		CCond m_CondWait;
		CMutex m_Mutex;
		CMutex m_MutexWait;

		TArrayPOD<SJob> m_Jobs;
		TArrayPOD<SThreadContext> m_Threads;
	};
}

#endif
