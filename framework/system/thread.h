// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// File: thread.h
//
// Copyright (C) Markus Buretorp
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

#ifndef FRAMEWORK_THREAD_H
#define FRAMEWORK_THREAD_H

#include <framework/base/base.h>

typedef puint FThreadHandle;
typedef void (*FThreadFunc)(void*);

const FThreadHandle F_THREAD_INVALID = -1;

// Creates a new thread
FThreadHandle FThread_Create(FThreadFunc pfnFunc, void* pData = 0x0);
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

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Class:		FMutex
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
class FMutex
{
	friend class FCondition;

public:
	FMutex();
	FMutex(const FMutex&);
	~FMutex();

	void Lock();
	void Unlock();

private:
	void operator = (const FMutex&) {}

private:
	void* m_hMutex;
	bool m_bOwner : 1;
};

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Class:		FCondition
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
class FCondition
{
	F_CLASS_COPYPROTECT(FCondition);

public:
	FCondition();
	~FCondition();

	void Wait(const FMutex&);
	void Signal();
	void Broadcast();

private:
	void* m_hHandle;
};

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Class:		FMutexLock
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
class FMutexLock
{
	F_CLASS_COPYPROTECT(FMutexLock);

public:
	F_FORCEINLINE FMutexLock(FMutex Mutex) : m_Mutex(Mutex) { m_Mutex.Lock(); }
	F_FORCEINLINE FMutexLock(FMutex *Mutex) : m_Mutex(*Mutex) { m_Mutex.Lock(); }
	F_FORCEINLINE ~FMutexLock() { m_Mutex.Unlock(); }

private:
	FMutex m_Mutex;
};

#endif
