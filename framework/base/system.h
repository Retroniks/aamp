// ----------------------------------------------------------------
// File: system.h
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#ifndef FRAMEWORK_SYSTEM
#define FRAMEWORK_SYSTEM

#include "base.h"
#include "signal.h"

namespace NFramework
{
	typedef void (*ThreadFunc)(void *);
	
	extern TSignal0 AbortSignal;

	// Machine
	int		GetNumLogicalProcessors();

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
		CMutex(int Mutex);
		CMutex(const CMutex &);
		~CMutex();

		void	Lock();
		void	Unlock();
		int		GetMutexId() const { return m_Mutex; }

	private:
		void operator = (const CMutex &) {}

	private:
		int		m_Mutex;
		bool	m_Owner;
	};

	class CScopeMutex
	{
	public:
		CScopeMutex(CMutex Mutex) : m_Mutex(Mutex)	{ m_Mutex.Lock(); }
		~CScopeMutex()								{ m_Mutex.Unlock(); }

	private:
		CMutex m_Mutex;
	};

	#define SCOPE_MUTEX(x) CScopeMutex ScopeMutex(x)
}

#endif
