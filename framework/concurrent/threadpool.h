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

	typedef int JobT;
	typedef TFunction0<> JobFuncT;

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
			JobT			m_hJob;
			JobFuncT*		m_pFunc;
		};

		struct SThreadContext
		{
			SThreadContext() : m_hRunningJob(CONC_INVALID_JOB) { }

			JobT			m_hRunningJob;
			int16			m_iThread;
			ThreadT			m_hThread;
			CThreadPool*	m_pThreadPool;
		};

	public:
		CThreadPool(int nWorkerThreads);
		~CThreadPool();

		// Adds a new job and returns a handle to it
		JobT AddJob(JobFuncT *, EConcPriority Priority = CONC_PRIORITY_MED);
		// Wait for job to complete
		void WaitJob(JobT hJob);
		// Wait for all jobs to complete
		void WaitAllJobs();

	private:
		bool IsJobComplete(JobT hJob);
		static void WorkerThread(void*);

	private:
		bool m_bTerminating;
		bool m_bSingleThread;

		int32 m_iMainThread;
		int32 m_hNextHandle;

		CCond m_Cond;
		CCond m_CondWait;
		CMutex m_Mutex;
		CMutex m_MutexWait;

		TArrayPOD<SJob> m_Jobs;
		TArrayPOD<SThreadContext> m_Threads;
	};
}

#endif
