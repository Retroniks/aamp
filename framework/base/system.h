// ----------------------------------------------------------------
// File: sys.h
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

	// Classes
	class CScopeMutex
	{
	public:
		CScopeMutex();
		~CScopeMutex();

	private:
		int m_Mutex;
	};

	#define DECLARE_SCOPE_MUTEX CScopeMutex mutex_
}

#endif
