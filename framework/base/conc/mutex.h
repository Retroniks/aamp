// ----------------------------------------------------------------
// File: mutex.h
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#pragma once

#include <framework/base/base.h>
#include <framework/base/conc/atomic.h>

// ----------------------------------------------------------------
// Class:		FMutexReentrant
// Description: N/A
// ----------------------------------------------------------------
class FMutexReentrant
{
	F_DISALLOW_COPY_AND_ASSIGN(FMutexReentrant);

	friend class FCondition;

public:
	FMutexReentrant();
	~FMutexReentrant();

	// Acquire mutex
	void Lock() const;
	// Release mutex
	void Unlock() const;

private:
	void* m_hHandle;
};

// ----------------------------------------------------------------
// Class:		FSpinLock
// Description: Not reentrant
// ----------------------------------------------------------------
class FSpinLock
{
	F_DISALLOW_COPY_AND_ASSIGN(FSpinLock);

public:
	FSpinLock();
	~FSpinLock();

	// Acquire spinlock
	void Lock() const;
	// Try to acquire the spinlock and returns true if succeeded
	bool TryLock() const;
	// Release spinlock
	void Unlock() const;

private:
	mutable FAtomic32 m_Lock;
};

// ----------------------------------------------------------------
// Class:		FCondition
// Description: N/A
// ----------------------------------------------------------------
class FCondition
{
	F_DISALLOW_COPY_AND_ASSIGN(FCondition);

public:
	FCondition();
	~FCondition();

	// Wait for condition. Input mutex must not be locked
	void Wait(const FMutexReentrant&);
	// Signal to one listener
	void Signal();
	// Signal to all listeners
	void Broadcast();

private:
	void* m_hHandle;
};

// ----------------------------------------------------------------
// Class:		FEvent
// Description: N/A
// ----------------------------------------------------------------
class FEvent
{
	F_DISALLOW_COPY_AND_ASSIGN(FEvent);

public:
	FEvent() { }
	~FEvent() { }

	// Wait for event
	void Wait() { m_Condition.Wait(m_Mutex); }
	// Signal event
	void Signal() { m_Condition.Signal(); }

private:
	FCondition m_Condition;
	FMutexReentrant m_Mutex;
};

// ----------------------------------------------------------------
// Class:		FScopeLock
// Description: N/A
// ----------------------------------------------------------------
template <typename T>
class FScopeLock
{
	F_DISALLOW_COPY_AND_ASSIGN(FScopeLock);

public:
	F_FORCEINLINE FScopeLock(const T& LockType) : m_LockType(&LockType) { m_LockType->Lock(); }
	F_FORCEINLINE FScopeLock(const T* LockType) : m_LockType(LockType) { m_LockType->Lock(); }
	F_FORCEINLINE ~FScopeLock() { m_LockType->Unlock(); }

private:
	const T* m_LockType;
};

// Acquire and release a mutex within a scope
#define F_SCOPE_LOCK_MUTEX(m) FScopeLock<FMutexReentrant> Lock##__LINE__(m)
// Acquire and release a spinlock within a scope
#define F_SCOPE_LOCK_SPINLOCK(m) FScopeLock<FSpinLock> Lock##__LINE__(m)
