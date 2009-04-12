// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// File: system.h
//
// Copyright (C) Markus Buretorp
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

#ifndef FRAMEWORK_SYSTEM
#define FRAMEWORK_SYSTEM

#include "base.h"
#include "signal.h"

namespace NFramework
{
	typedef void (*ThreadFunc)(void *);

	enum
	{
		MUTEX_INVALID = 0,
		THREAD_INVALID = -1
	};

	// Machine
	int		GetNumLogicalProcessors();

	// Time
	void	Sleep(fp32 Seconds);
	fp32	GetTime32();
	fp64	GetTime64();

	// Threading
	int		CreateThread(ThreadFunc Func, void *pData = 0x0);
	void	DestroyThread(int hThread);
	void	WaitThread(int hThread);
	bool	IsThreadRunning(int hThread);
	int		GetThread();

	int		CreateMutex();
	void	DestroyMutex(int Mutex);
	void	LockMutex(int Mutex);
	void	UnlockMutex(int Mutex);

	// Signals
	extern TSignal0 g_AbortSignal;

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
		bool	m_bOwner;
	};

	// Mutex scope locker
	class CScopeMutex
	{
	public:
		CScopeMutex(CMutex Mutex) : m_Mutex(Mutex)	{ m_Mutex.Lock(); }
		~CScopeMutex()								{ m_Mutex.Unlock(); }

	private:
		CMutex m_Mutex;
	};
}

// Macros
#define FW_SCOPEMUTEX(x) CScopeMutex ScopeMutex(x)

#endif
