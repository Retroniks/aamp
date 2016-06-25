// ----------------------------------------------------------------
// File: base_c++11.cpp
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#include <mutex>
#include <thread>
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
void FSystem::ThreadSleep(fp32 Seconds)
{
	std::this_thread::sleep_for(std::chrono::microseconds(long(Seconds * 1000000.0f)));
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
	return std::hash<std::thread::id>()(std::this_thread::get_id());
	//return std::this_thread::get_id().hash();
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
	const fp64 Counter = (fp64)GetPerformanceCounter();
	const fp64 Frequency = (fp64)GetPerformanceFrequency();
	return Counter / Frequency;
}

//// ----------------------------------------------------------------
//// Function:	ClipboardSetText
//// Description: N/A
//// ----------------------------------------------------------------
//void FSystem::ClipboardSetText(const FString& Text)
//{
//	F_BREAKPOINT;
//}
//
//// ----------------------------------------------------------------
//// Function:	ClipboardGetText
//// Description: N/A
//// ----------------------------------------------------------------
//FString FSystem::ClipboardGetText()
//{
//	F_BREAKPOINT;
//	return "";
//}
//
//// ----------------------------------------------------------------
//// Function:	IsDebuggerPresent
//// Description: N/A
//// ----------------------------------------------------------------
//bool FSystem::IsDebuggerPresent()
//{
//	return false;
//}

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
void FThread::Create(const char* pName, LThreadFunc pfnFunc, void* pUserData)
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
