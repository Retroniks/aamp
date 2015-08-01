// ----------------------------------------------------------------
// File: mutex.h
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#pragma once

#include <framework/base/base.h>
#include <framework/base/concurrency/atomic.h>

// ----------------------------------------------------------------
// Class:		FMutex
// Description: Reentrant mutex
// ----------------------------------------------------------------
class FMutex
{
	F_DISALLOW_COPY_AND_ASSIGN(FMutex);

	friend class FCondition;

public:
	FMutex();
	~FMutex();

	// Acquire mutex
	void Lock() const;
	// Acquire mutex and returns true on success and false if already locked
	bool TryLock() const;
	// Release mutex
	void Unlock() const;

private:
	struct FMutexImpl* GetImpl() const { return (FMutexImpl*)m_ImplData; }
	uint8 m_ImplData[128];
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

	// Blocks calling thread until condition variable is woken. The mutex must be locked before entering this function!
	void Wait(const FMutex&);
	// Blocks calling thread until condition variable is woken or after the specified timeout. The mutex must be locked before entering this function!
	void WaitTimeout(const FMutex&, int TimeoutMsec);
	// Notify one waiting thread
	void Signal();
	// Notify all waiting thread
	void Broadcast();

private:
	struct FConditionImpl* GetImpl() { return (FConditionImpl*)m_aImplData; }
	uint8 m_aImplData[96];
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
	void Wait() { m_Mutex.Lock(); m_Condition.Wait(m_Mutex); m_Mutex.Unlock(); }
	// Signal event
	void Signal() { m_Mutex.Lock(); m_Condition.Signal(); m_Mutex.Unlock(); }

private:
	FCondition m_Condition;
	FMutex m_Mutex;
};

// ----------------------------------------------------------------
// Class:		FCriticalSectionScope
// Description: N/A
// ----------------------------------------------------------------
template <typename T>
class FCriticalSectionScope
{
	F_DISALLOW_COPY_AND_ASSIGN(FCriticalSectionScope);

public:
	F_FORCEINLINE FCriticalSectionScope(const T& LockType) : m_LockType(&LockType) { m_LockType->Lock(); }
	F_FORCEINLINE FCriticalSectionScope(const T* LockType) : m_LockType(LockType) { m_LockType->Lock(); }
	F_FORCEINLINE ~FCriticalSectionScope() { m_LockType->Unlock(); }

private:
	const T* m_LockType;
};

// Acquire and release within a scope
#define F_CRITICAL_SECTION_SCOPE(Type, Object) FCriticalSectionScope<Type> CriticalSectionScope##__LINE__(Object)
