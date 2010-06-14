// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// File: thread.h
//
// Copyright (C) Markus Buretorp
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

#ifndef FRAMEWORK_THREAD_H
#define FRAMEWORK_THREAD_H

#include <framework/base/base.h>

typedef void* FCondHandle;
typedef void* FMutexHandle;
typedef pint FThreadHandle;
typedef void (*FThreadFunc)(void *);

const FCondHandle F_COND_INVALID = 0;
const FMutexHandle F_MUTEX_INVALID = 0;
const FThreadHandle F_THREAD_INVALID = -1;

// Creates a new thread
FThreadHandle FThread_Create(FThreadFunc pfnFunc, void *pData = 0x0);
// Returns the current thread
FThreadHandle FThread_GetHandle();
// Destroys the specified thread
void FThread_Destroy(FThreadHandle hThread);
// Waits for the specified thread to finish
void FThread_Wait(FThreadHandle hThread);
// Returns true if the specified thread is running
bool FThread_IsActive(FThreadHandle hThread);
// Suspend thread execution for the time specified
void FThread_Sleep(fp32 Seconds);
// Yield execution in favor for threads
void FThread_Yield();

// POSIX condition variables
FCondHandle	FCond_Create();
void FCond_Destroy(FCondHandle);
void FCond_Wait(FCondHandle, FMutexHandle);
void FCond_Signal(FCondHandle);
void FCond_Broadcast(FCondHandle);

// Mutex
FMutexHandle FMutex_Create(bool bLock = false);
void FMutex_Destroy(FMutexHandle hMutex);
void FMutex_Lock(FMutexHandle hMutex);
void FMutex_Unlock(FMutexHandle hMutex);

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Class:		FMutex
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
class FMutex
{
public:
	FMutex();
	FMutex(FMutexHandle hMutex);
	FMutex(const FMutex &);
	~FMutex();

	void Lock();
	void Unlock();

	operator FMutexHandle () const { return m_hMutex; }

private:
	void operator = (const FMutex &) {}

private:
	FMutexHandle m_hMutex;
	bool m_bOwner : 1;
};

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Class:		FCond
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
class FCond
{
	F_CLASS_COPYPROTECT(FCond);

public:
	FCond();
	~FCond();

	void Wait(const FMutex &);
	void Signal();
	void Broadcast();

private:
	FCondHandle m_hCond;
};

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Class:		FMutexLock
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
class FMutexLock
{
	F_CLASS_COPYPROTECT(FMutexLock);

public:
	F_FORCEINLINE FMutexLock(FMutex Mutex) : m_pMutex(&Mutex)	{ m_pMutex->Lock(); }
	F_FORCEINLINE ~FMutexLock()									{ m_pMutex->Unlock(); }

private:
	FMutex* m_pMutex;
};

#endif
