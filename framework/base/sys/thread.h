// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// File: thread.h
//
// Copyright (C) Markus Buretorp
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

#pragma once

#include <framework/base/base.h>

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Class:		FThread
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
class FThread
{
	F_CLASS_COPYPROTECT(FThread);

public:
	typedef void (*LThreadFunc)(FThread*, void*);

	FThread();
	~FThread();

	// Creates a new thread
	void Create(const char* pName, LThreadFunc pfnFunc, void* pUserData = 0x0);
	// Waits for thread to exit
	void Wait();
	// Sets the terminate flag and calls Wait
	void Terminate() { m_bTerminate = true; Wait(); }
	// Returns true if we are terminating
	bool IsTerminating() const { return m_bTerminate; }

private:
	volatile bool m_bTerminate;
	struct FThreadPrivateData* m_pPrivateData;
	uint8 m_PrivateStorage[32 - 8];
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
	// Unlock mutex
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
