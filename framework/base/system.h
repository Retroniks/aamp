// ----------------------------------------------------------------
// File: system.h
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#ifndef FRAMEWORK_SYS
#define FRAMEWORK_SYS

#include "base.h"

namespace NFramework
{
	typedef void (*ThreadFunc)(void *);

	// Debug utilities
	void	Breakpoint();

	// Time
	void	Sleep(fp32 Seconds);
	fp32	GetTime();

	// Threading
	int		CreateThread(ThreadFunc Func, void *pData = 0x0);
	void	DestroyThread(int Thread);
	void	WaitThread(int Thread);
	int		GetThread();

	int		CreateMutex();
	void	DestroyMutex(int Mutex);
	void	LockMutex(int Mutex);
	void	UnlockMutex(int Mutex);

	// High-level abstraction of mutexes
	class CMutex
	{
	public:
		CMutex();
		~CMutex();

		void Lock();
		void Unlock();

	private:
		CMutex(const CMutex &) {}
		void operator = (const CMutex &) {}

	private:
		int m_Mutex;
	};

	class CScopeMutex
	{
	public:
		CScopeMutex(CMutex &rSpinlock) : m_rSpinlock(rSpinlock)	{ m_rSpinlock.Lock(); }
		~CScopeMutex()												{ m_rSpinlock.Unlock(); }

	private:
		CMutex& m_rSpinlock;
	};

	#define SCOPE_SPINLOCK(x) CScopeMutex ScopeSpinlock(x)
}

#endif
