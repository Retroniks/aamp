// ----------------------------------------------------------------
// File: base_std_mutex.cpp
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#include <mutex>
#include <condition_variable>
#include <framework/base/concurrency/mutex.h>

// ----------------------------------------------------------------
// Struct:		FMutexImpl
// Description:	N/A
// ----------------------------------------------------------------
struct FMutexImpl
{
	std::recursive_mutex m_Mutex;
};

// ----------------------------------------------------------------
// Function:	FMutex
// Description:	N/A
// ----------------------------------------------------------------
FMutex::FMutex()
{
	F_ASSERT_STATIC(sizeof(FMutexImpl) < sizeof(m_aImplStorage));
	FPlacementNew<FMutexImpl>(m_aImplStorage);
}

// ----------------------------------------------------------------
// Function:	~FMutex
// Description:	N/A
// ----------------------------------------------------------------
FMutex::~FMutex()
{
	GetImpl()->~FMutexImpl();
}

// ----------------------------------------------------------------
// Function:	Lock
// Description:	N/A
// ----------------------------------------------------------------
void FMutex::Lock() const
{
	GetImpl()->m_Mutex.lock();
}

// ----------------------------------------------------------------
// Function:	TryLock
// Description:	N/A
// ----------------------------------------------------------------
bool FMutex::TryLock() const
{
	return GetImpl()->m_Mutex.try_lock();
}

// ----------------------------------------------------------------
// Function:	Unlock
// Description:	N/A
// ----------------------------------------------------------------
void FMutex::Unlock() const
{
	GetImpl()->m_Mutex.unlock();
}

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

// ----------------------------------------------------------------
// Struct:		FConditionImpl
// Description:	N/A
// ----------------------------------------------------------------
struct FConditionImpl
{
	std::condition_variable_any m_Cond;
};

// ----------------------------------------------------------------
// Function:	FCondition
// Description:	N/A
// ----------------------------------------------------------------
FCondition::FCondition()
{
	F_ASSERT_STATIC(sizeof(FConditionImpl) < sizeof(m_aImplStorage));
	FPlacementNew<FConditionImpl>(m_aImplStorage);
}

// ----------------------------------------------------------------
// Function:	~FCondition
// Description:	N/A
// ----------------------------------------------------------------
FCondition::~FCondition()
{
	GetImpl()->~FConditionImpl();
}

// ----------------------------------------------------------------
// Function:	Wait
// Description:	N/A
// ----------------------------------------------------------------
void FCondition::Wait(const FMutex& Mutex)
{
	GetImpl()->m_Cond.wait(Mutex.GetImpl()->m_Mutex);
}

// ----------------------------------------------------------------
// Function:	WaitTimeout
// Description:	N/A
// ----------------------------------------------------------------
void FCondition::WaitTimeout(const FMutex& Mutex, int TimeoutMsec)
{
	GetImpl()->m_Cond.wait_for(Mutex.GetImpl()->m_Mutex, std::chrono::milliseconds(TimeoutMsec));
}

// ----------------------------------------------------------------
// Function:	Signal
// Description:	N/A
// ----------------------------------------------------------------
void FCondition::Signal()
{
	GetImpl()->m_Cond.notify_one();
}

// ----------------------------------------------------------------
// Function:	Broadcast
// Description:	N/A
// ----------------------------------------------------------------
void FCondition::Broadcast()
{
	GetImpl()->m_Cond.notify_all();
}
