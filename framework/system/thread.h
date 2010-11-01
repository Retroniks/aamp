// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// File: thread.h
//
// Copyright (C) Markus Buretorp
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

#ifndef FRAMEWORK_THREAD_H
#define FRAMEWORK_THREAD_H

#include <framework/base/base.h>

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Class:		FThread
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
class FThread
{
	typedef void (*LThreadFunc)(void*);

public:
	FThread();
	~FThread();

	// Creates a new thread
	void Create(LThreadFunc pfnFunc, void* pData = 0x0);
	// Destroys the specified thread
	void Destroy();
	// Waits for the specified thread to finish
	void Wait();
	// Returns true if thread is running and false if not
	bool TryWait();

private:
	pint m_hHandle;
};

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

	// Lock mutex
	void Lock();
	// Unloc mutex
	void Unlock();

private:
	void operator = (const FMutex&) {}

private:
	void* m_hHandle;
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

	// Wait for condition. Input mutex must not be locked
	void Wait(const FMutex&);
	// Signal to one listener
	void Signal();
	// Signal to all listeners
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
