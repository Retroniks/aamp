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
	struct FMutexReentrantImpl* GetImpl() const { return (FMutexReentrantImpl*)m_ImplData; }
	uint8 m_ImplData[16];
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

	// Blocks calling thread until condition variable is woken. Input mutex must not be locked
	void Wait(const FMutexReentrant&);
	// Blocks calling thread until condition variable is woken or after the specified timeout. Input mutex must not be locked
	void WaitTimeout(const FMutexReentrant&, int TimeoutMsec);
	// Notify one waiting thread
	void Signal();
	// Notify all waiting thread
	void Broadcast();

private:
	struct FConditionImpl* GetImpl() { return (FConditionImpl*)m_ImplData; }
	uint8 m_ImplData[32];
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
