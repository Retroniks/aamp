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
	F_CLASS_COPYPROTECT(FMutex);

	friend class FCondition;

public:
	FMutex();
	~FMutex();

	// Lock mutex
	void Lock();
	// Unlock mutex
	void Unlock();

private:
	void* m_hHandle;
};

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Class:		FSpinLock
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
class FSpinLock
{
	F_CLASS_COPYPROTECT(FSpinLock);

public:
	FSpinLock();
	~FSpinLock();

	// Lock spinlock
	void Lock();
	// Try to lock spinlock and returns true if succeeded
	bool TryLock();
	// Unlock spinlock
	void Unlock();

private:
	uint32 m_Lock;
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
// Class:		FScopeLock
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
template <typename T>
class FScopeLock
{
	F_CLASS_COPYPROTECT(FScopeLock);

public:
	F_FORCEINLINE FScopeLock(T& LockType) : m_LockType(&LockType) { m_LockType->Lock(); }
	F_FORCEINLINE FScopeLock(T* LockType) : m_LockType(LockType) { m_LockType->Lock(); }
	F_FORCEINLINE ~FScopeLock() { m_LockType->Unlock(); }

private:
	T* m_LockType;
};

// Lock mutex macro
#define F_SCOPE_LOCK_MUTEX(m) FScopeLock<FMutex> Lock##__LINE__(m)
// Lock spinlock macro
#define F_SCOPE_LOCK_SPINLOCK(m) FScopeLock<FSpinLock> Lock##__LINE__(m)
