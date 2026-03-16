// ----------------------------------------------------------------
// File: base_sdl.cpp
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#include <SDL3/SDL.h>
#include <framework/base/system/system.h>
#include <framework/base/concurrency/mutex.h>
#include <framework/base/concurrency/thread.h>

// ----------------------------------------------------------------
// Function:	PlatformInitialize
// Description: N/A
// ----------------------------------------------------------------
void FSystem::PlatformInitialize()
{
	// Initialize SDL
	SDL_Init(0);

	// Log SDL version
	{
		constexpr int CompiledVersion = SDL_VERSION;
		const int RuntimeVersion = SDL_GetVersion();

		FLog::Info("[SDLApp] SDL version %d.%d.%d (runtime %d.%d.%d)",
			SDL_VERSIONNUM_MAJOR(CompiledVersion), SDL_VERSIONNUM_MINOR(CompiledVersion), SDL_VERSIONNUM_MICRO(CompiledVersion),
			SDL_VERSIONNUM_MAJOR(RuntimeVersion), SDL_VERSIONNUM_MINOR(RuntimeVersion), SDL_VERSIONNUM_MICRO(RuntimeVersion)
		);

		F_ASSERT_MSG(CompiledVersion == RuntimeVersion, "sdl3.dll version mismatch");
	}
}

// ----------------------------------------------------------------
// Function:	PlatformInitialize2
// Description: N/A
// ----------------------------------------------------------------
void FSystem::PlatformInitialize2()
{
	// Retrieve system info
	m_SystemInfo->m_nHardwareThreads = SDL_GetNumLogicalCPUCores();
}

// ----------------------------------------------------------------
// Function:	PlatformFinalize
// Description: N/A
// ----------------------------------------------------------------
void FSystem::PlatformFinalize()
{
	// Terminate SDL
	SDL_Quit();
}

// ----------------------------------------------------------------
// Function:	ThreadSleep
// Description: N/A
// ----------------------------------------------------------------
void FSystem::ThreadSleep(fp64 Seconds)
{
	SDL_DelayNS(Uint64(Seconds * 1000000000.0));
}

// ----------------------------------------------------------------
// Function:	ThreadYield
// Description: N/A
// ----------------------------------------------------------------
void FSystem::ThreadYield()
{
	SDL_DelayNS(0);
}

// ----------------------------------------------------------------
// Function:	GetCallingThreadId
// Description: N/A
// ----------------------------------------------------------------
FThreadId FSystem::GetCallingThreadId()
{
	return SDL_GetCurrentThreadID();
}

// ----------------------------------------------------------------
// Function:	GetPerformanceCounter
// Description: N/A
// ----------------------------------------------------------------
uint64 FSystem::GetPerformanceCounter()
{
	return SDL_GetPerformanceCounter();
}

// ----------------------------------------------------------------
// Function:	GetPerformanceFrequency
// Description: N/A
// ----------------------------------------------------------------
uint64 FSystem::GetPerformanceFrequency()
{
	return SDL_GetPerformanceFrequency();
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
void FSystem::SetClipboardText(const FString& Text)
{
	SDL_SetClipboardText(Text.GetPtr());
}

// ----------------------------------------------------------------
// Function:	GetClipboardText
// Description: N/A
// ----------------------------------------------------------------
FString FSystem::GetClipboardText()
{
	return SDL_GetClipboardText();
}

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

// ----------------------------------------------------------------
// Class:		FThreadImpl
// Description: N/A
// ----------------------------------------------------------------
struct FThreadImpl
{
	SDL_Thread* m_hThread = nullptr;
	FThread::LThreadFunc m_pfnFunc;
	FThread* m_pThread = nullptr;
	FThread::LPriority m_Priority = FThread::LPriority::NORMAL;
	void* m_pUserData = nullptr;
};

// ----------------------------------------------------------------
// Function:	SDLThreadMain
// Description: N/A
// ----------------------------------------------------------------
static int SDLThreadMain(void* pData)
{
	FThreadImpl* pThreadData = (FThreadImpl*)pData;

	// Set priority
	switch (pThreadData->m_Priority)
	{
	case FThread::LPriority::LOW:
		SDL_SetCurrentThreadPriority(SDL_THREAD_PRIORITY_LOW);
		break;
	case FThread::LPriority::NORMAL:
		SDL_SetCurrentThreadPriority(SDL_THREAD_PRIORITY_NORMAL);
		break;
	case FThread::LPriority::HIGH:
		SDL_SetCurrentThreadPriority(SDL_THREAD_PRIORITY_HIGH);
		break;
	case FThread::LPriority::CRITICAL:
		SDL_SetCurrentThreadPriority(SDL_THREAD_PRIORITY_TIME_CRITICAL);
		break;
	}

	// Call entry function
	pThreadData->m_pfnFunc(pThreadData->m_pThread, pThreadData->m_pUserData);

	return 0;
}

// ----------------------------------------------------------------
// Function:	FThread
// Description: N/A
// ----------------------------------------------------------------
FThread::FThread() : m_bTerminate(false)
{
	F_ASSERT_STATIC(sizeof(FThreadImpl) < sizeof(m_aImplData));
	FPlacementNew<FThreadImpl>(m_aImplData);
	GetImpl()->m_pThread = this;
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
void FThread::Create(const char* pName, LThreadFunc pfnFunc, void* pUserData, LPriority Priority)
{
	F_ASSERT(GetImpl()->m_hThread == nullptr);
	GetImpl()->m_pfnFunc = pfnFunc;
	GetImpl()->m_Priority = Priority;
	GetImpl()->m_pUserData = pUserData;
	GetImpl()->m_hThread = SDL_CreateThread(SDLThreadMain, pName, GetImpl());
}

// ----------------------------------------------------------------
// Function:	Wait
// Description: N/A
// ----------------------------------------------------------------
void FThread::Wait()
{
	if (GetImpl()->m_hThread != nullptr)
	{
		SDL_WaitThread(GetImpl()->m_hThread, nullptr);
		GetImpl()->m_hThread = nullptr;
	}
}

// ----------------------------------------------------------------
// Function:	Terminate
// Description: N/A
// ----------------------------------------------------------------
void FThread::Terminate(bool bWait)
{
	m_bTerminate = true;

	if (bWait && GetImpl()->m_hThread != nullptr)
		Wait();
}

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

struct FMutexImpl
{
	SDL_Mutex* m_pMutex;
};

// ----------------------------------------------------------------
// Function:	FMutex
// Description: N/A
// ----------------------------------------------------------------
FMutex::FMutex()
{
	F_ASSERT_STATIC(sizeof(FMutexImpl) < sizeof(m_ImplData));
	FPlacementNew<FMutexImpl>(m_ImplData);
	GetImpl()->m_pMutex = SDL_CreateMutex();
}

// ----------------------------------------------------------------
// Function:	~FMutex
// Description: N/A
// ----------------------------------------------------------------
FMutex::~FMutex()
{
	SDL_DestroyMutex(GetImpl()->m_pMutex);
	GetImpl()->~FMutexImpl();
}

// ----------------------------------------------------------------
// Function:	Lock
// Description: N/A
// ----------------------------------------------------------------
void FMutex::Lock() const
{
	SDL_LockMutex(GetImpl()->m_pMutex);
}

// ----------------------------------------------------------------
// Function:	TryLock
// Description: N/A
// ----------------------------------------------------------------
bool FMutex::TryLock() const
{
	return SDL_TryLockMutex(GetImpl()->m_pMutex) == 0;
}

// ----------------------------------------------------------------
// Function:	Unlock
// Description: N/A
// ----------------------------------------------------------------
void FMutex::Unlock() const
{
	SDL_UnlockMutex(GetImpl()->m_pMutex);
}

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

struct FConditionImpl
{
	SDL_Condition* m_pCond;
};

// ----------------------------------------------------------------
// Function:	FCondition
// Description: N/A
// ----------------------------------------------------------------
FCondition::FCondition()
{
	F_ASSERT_STATIC(sizeof(FConditionImpl) < sizeof(m_aImplData));
	FPlacementNew<FConditionImpl>(m_aImplData);
	GetImpl()->m_pCond = SDL_CreateCondition();
}

// ----------------------------------------------------------------
// Function:	~FCondition
// Description: N/A
// ----------------------------------------------------------------
FCondition::~FCondition()
{
	SDL_DestroyCondition(GetImpl()->m_pCond);
	GetImpl()->~FConditionImpl();
}

// ----------------------------------------------------------------
// Function:	Wait
// Description: N/A
// ----------------------------------------------------------------
void FCondition::Wait(const FMutex& Mutex)
{
	SDL_WaitCondition(GetImpl()->m_pCond, Mutex.GetImpl()->m_pMutex);
}

// ----------------------------------------------------------------
// Function:	WaitTimeout
// Description: N/A
// ----------------------------------------------------------------
void FCondition::WaitTimeout(const FMutex& Mutex, int TimeoutMsec)
{
	SDL_WaitConditionTimeout(GetImpl()->m_pCond, Mutex.GetImpl()->m_pMutex, TimeoutMsec);
}

// ----------------------------------------------------------------
// Function:	Signal
// Description: N/A
// ----------------------------------------------------------------
void FCondition::Signal()
{
	SDL_SignalCondition(GetImpl()->m_pCond);
}

// ----------------------------------------------------------------
// Function:	Broadcast
// Description: N/A
// ----------------------------------------------------------------
void FCondition::Broadcast()
{
	SDL_BroadcastCondition(GetImpl()->m_pCond);
}
