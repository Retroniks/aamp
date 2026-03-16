// ----------------------------------------------------------------
// File: base_c++11.cpp
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#include <mutex>
#include <thread>
#include <chrono>
#include <condition_variable>
#include <framework/base/system/system.h>
#include <framework/base/concurrency/mutex.h>
#include <framework/base/concurrency/thread.h>

//#undef new
//#undef delete

// ----------------------------------------------------------------
// Function:	PlatformInitialize
// Description: N/A
// ----------------------------------------------------------------
void FSystem::PlatformInitialize()
{
}

// ----------------------------------------------------------------
// Function:	PlatformInitialize2
// Description: N/A
// ----------------------------------------------------------------
void FSystem::PlatformInitialize2()
{
	// Retrieve system info
	m_SystemInfo->m_nHardwareThreads = std::thread::hardware_concurrency();
}

// ----------------------------------------------------------------
// Function:	PlatformFinalize
// Description: N/A
// ----------------------------------------------------------------
void FSystem::PlatformFinalize()
{
}

// ----------------------------------------------------------------
// Function:	ThreadSleep
// Description: N/A
// ----------------------------------------------------------------
void FSystem::ThreadSleep(fp64 Seconds)
{
	const auto ns = std::chrono::nanoseconds(int64(Seconds * 1000000000.0));
	std::this_thread::sleep_for(ns);
}

// ----------------------------------------------------------------
// Function:	ThreadYield
// Description: N/A
// ----------------------------------------------------------------
void FSystem::ThreadYield()
{
	std::this_thread::yield();
}

// ----------------------------------------------------------------
// Function:	GetCallingThreadId
// Description: N/A
// ----------------------------------------------------------------
FThreadId FSystem::GetCallingThreadId()
{
	const auto ThreadHash = std::hash<std::thread::id>()(std::this_thread::get_id());
	return FThreadId{ThreadHash};
}

// ----------------------------------------------------------------
// Function:	GetPerformanceCounter
// Description: N/A
// ----------------------------------------------------------------
uint64 FSystem::GetPerformanceCounter()
{
	return std::chrono::high_resolution_clock::now().time_since_epoch().count();
}

// ----------------------------------------------------------------
// Function:	GetPerformanceFrequency
// Description: N/A
// ----------------------------------------------------------------
uint64 FSystem::GetPerformanceFrequency()
{
	return 1000000000ULL;
}

// ----------------------------------------------------------------
// Function:	GetTime
// Description: N/A
// ----------------------------------------------------------------
FTime FSystem::GetTime()
{
	const uint64 Counter = GetPerformanceCounter();
	const uint64 Frequency = GetPerformanceFrequency();
	return FTime::FromNanoseconds(int64(Counter * 1000000000ULL / Frequency));
}

// ----------------------------------------------------------------
// Function:	SetClipboardText
// Description: N/A
// ----------------------------------------------------------------
void FSystem::SetClipboardText(const FString& /*Text*/)
{
}

// ----------------------------------------------------------------
// Function:	GetClipboardText
// Description: N/A
// ----------------------------------------------------------------
FString FSystem::GetClipboardText()
{
	return "";
}

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

// ----------------------------------------------------------------
// Class:		FThreadImpl
// Description: N/A
// ----------------------------------------------------------------
struct FThreadImpl
{
	std::thread m_StdThread;
};

// ----------------------------------------------------------------
// Function:	FThread
// Description: N/A
// ----------------------------------------------------------------
FThread::FThread() : m_bTerminate(false)
{
	F_ASSERT_STATIC(sizeof(FThreadImpl) < sizeof(m_aImplData));
	FPlacementNew<FThreadImpl>(m_aImplData);
}

// ----------------------------------------------------------------
// Function:	~FThread
// Description: N/A
// ----------------------------------------------------------------
FThread::~FThread()
{
	Terminate(true);
	GetImpl()->~FThreadImpl();
}

// ----------------------------------------------------------------
// Function:	Create
// Description: N/A
// ----------------------------------------------------------------
void FThread::Create(const char* /*pName*/, LThreadFunc pfnFunc, void* pUserData, LPriority /*Priority*/)
{
	GetImpl()->m_StdThread = std::thread(pfnFunc, this, pUserData);
}

// ----------------------------------------------------------------
// Function:	Wait
// Description: N/A
// ----------------------------------------------------------------
void FThread::Wait()
{
	if (GetImpl()->m_StdThread.joinable())
		GetImpl()->m_StdThread.join();
}

// ----------------------------------------------------------------
// Function:	Terminate
// Description: N/A
// ----------------------------------------------------------------
void FThread::Terminate(bool bWait)
{
	m_bTerminate = true;

	if (bWait)
		Wait();
}

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

struct FMutexImpl
{
	std::recursive_mutex m_Mutex;
};

// ----------------------------------------------------------------
// Function:	FMutex
// Description: N/A
// ----------------------------------------------------------------
FMutex::FMutex()
{
	F_ASSERT_STATIC(sizeof(FMutexImpl) < sizeof(m_ImplData));
	FPlacementNew<FMutexImpl>(m_ImplData);
}

// ----------------------------------------------------------------
// Function:	~FMutex
// Description: N/A
// ----------------------------------------------------------------
FMutex::~FMutex()
{
	GetImpl()->~FMutexImpl();
}

// ----------------------------------------------------------------
// Function:	Lock
// Description: N/A
// ----------------------------------------------------------------
void FMutex::Lock() const
{
	GetImpl()->m_Mutex.lock();
}

// ----------------------------------------------------------------
// Function:	TryLock
// Description: N/A
// ----------------------------------------------------------------
bool FMutex::TryLock() const
{
	return GetImpl()->m_Mutex.try_lock();
}

// ----------------------------------------------------------------
// Function:	Unlock
// Description: N/A
// ----------------------------------------------------------------
void FMutex::Unlock() const
{
	GetImpl()->m_Mutex.unlock();
}

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

struct FConditionImpl
{
	std::condition_variable_any m_Cond;
};

// ----------------------------------------------------------------
// Function:	FCondition
// Description: N/A
// ----------------------------------------------------------------
FCondition::FCondition()
{
	F_ASSERT_STATIC(sizeof(FConditionImpl) < sizeof(m_aImplData));
	FPlacementNew<FConditionImpl>(m_aImplData);
}

// ----------------------------------------------------------------
// Function:	~FCondition
// Description: N/A
// ----------------------------------------------------------------
FCondition::~FCondition()
{
	GetImpl()->~FConditionImpl();
}

// ----------------------------------------------------------------
// Function:	Wait
// Description: N/A
// ----------------------------------------------------------------
void FCondition::Wait(const FMutex& Mutex)
{
	GetImpl()->m_Cond.wait(Mutex.GetImpl()->m_Mutex);
}

// ----------------------------------------------------------------
// Function:	WaitTimeout
// Description: N/A
// ----------------------------------------------------------------
void FCondition::WaitTimeout(const FMutex& Mutex, int TimeoutMsec)
{
	GetImpl()->m_Cond.wait_for(Mutex.GetImpl()->m_Mutex, std::chrono::milliseconds(TimeoutMsec));
}

// ----------------------------------------------------------------
// Function:	Signal
// Description: N/A
// ----------------------------------------------------------------
void FCondition::Signal()
{
	GetImpl()->m_Cond.notify_one();
}

// ----------------------------------------------------------------
// Function:	Broadcast
// Description: N/A
// ----------------------------------------------------------------
void FCondition::Broadcast()
{
	GetImpl()->m_Cond.notify_all();
}
