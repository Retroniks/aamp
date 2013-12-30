// ----------------------------------------------------------------
// File: base_sdl.cpp
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#include <SDL2/SDL.h>
#include <framework/base/sys/sys.h>
#include <framework/base/conc/mutex.h>
#include <framework/base/conc/thread.h>

// ----------------------------------------------------------------
// Function:	PlatformInitialize
// Description: N/A
// ----------------------------------------------------------------
void FSystem::PlatformInitialize()
{
	// Initialize SDL
	SDL_Init(SDL_INIT_TIMER | SDL_INIT_JOYSTICK);
}

// ----------------------------------------------------------------
// Function:	PlatformInitialize2
// Description: N/A
// ----------------------------------------------------------------
void FSystem::PlatformInitialize2()
{
	// Retrieve system info
	m_SystemInfo->m_nHardwareThreads = SDL_GetCPUCount();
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
void FSystem::ThreadSleep(fp32 Seconds)
{
	SDL_Delay(Uint32(Seconds * 1000.0f));
}

// ----------------------------------------------------------------
// Function:	ThreadYield
// Description: N/A
// ----------------------------------------------------------------
void FSystem::ThreadYield()
{
	SDL_Delay(0);
}

// ----------------------------------------------------------------
// Function:	ThreadGetCallingHandle
// Description: N/A
// ----------------------------------------------------------------
int64 FSystem::ThreadGetCallingHandle()
{
	return SDL_ThreadID();
}

// ----------------------------------------------------------------
// Function:	GetTime
// Description: N/A
// ----------------------------------------------------------------
FTime FSystem::GetTime()
{
	fp64 Counter = (fp64)SDL_GetPerformanceCounter();
	fp64 Frequency = (fp64)SDL_GetPerformanceFrequency();
	return Counter / Frequency;
}

// ----------------------------------------------------------------
// Function:	ClipboardSetText
// Description: N/A
// ----------------------------------------------------------------
void FSystem::ClipboardSetText(const FString& Text)
{
	SDL_SetClipboardText(Text.GetPtr());
}

// ----------------------------------------------------------------
// Function:	ClipboardGetText
// Description: N/A
// ----------------------------------------------------------------
FString FSystem::ClipboardGetText()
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
	FThreadImpl() : m_hThread(nullptr) { }
	~FThreadImpl() { }

	SDL_Thread* m_hThread;
	FThread::LThreadFunc m_pfnFunc;
	FThread* m_pThread;
	void* m_pUserData;
};

// ----------------------------------------------------------------
// Function:	SDLThreadMain
// Description: N/A
// ----------------------------------------------------------------
static int SDLThreadMain(void* pData)
{
	FThreadImpl* pThreadData = (FThreadImpl*)pData;
	pThreadData->m_pfnFunc(pThreadData->m_pThread, pThreadData->m_pUserData);
	return 0;
}

// ----------------------------------------------------------------
// Function:	FThread
// Description: N/A
// ----------------------------------------------------------------
FThread::FThread() : m_bTerminate(false)
{
	F_ASSERT_STATIC(sizeof(FThreadImpl) < sizeof(m_ImplData));
	FPlacementNew<FThreadImpl>(m_ImplData);
	GetImpl()->m_pThread = this;
}

// ----------------------------------------------------------------
// Function:	~FThread
// Description: N/A
// ----------------------------------------------------------------
FThread::~FThread()
{
	Terminate();
	GetImpl()->~FThreadImpl();
}

// ----------------------------------------------------------------
// Function:	Create
// Description: N/A
// ----------------------------------------------------------------
void FThread::Create(const char* pName, LThreadFunc pfnFunc, void* pUserData)
{
	F_ASSERT(GetImpl()->m_hThread == nullptr);
	GetImpl()->m_pfnFunc = pfnFunc;
	GetImpl()->m_pUserData = pUserData;
	GetImpl()->m_hThread = SDL_CreateThread(SDLThreadMain, pName, GetImpl());
}

// ----------------------------------------------------------------
// Function:	Wait
// Description: N/A
// ----------------------------------------------------------------
void FThread::Wait()
{
	F_ASSERT(GetImpl()->m_hThread != nullptr);
	SDL_WaitThread(GetImpl()->m_hThread, nullptr);
	GetImpl()->m_hThread = nullptr;
}

// ----------------------------------------------------------------
// Function:	Terminate
// Description: N/A
// ----------------------------------------------------------------
void FThread::Terminate()
{
	m_bTerminate = true;

	if (GetImpl()->m_hThread != nullptr)
		Wait();
}

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

struct FMutexReentrantImpl
{
	SDL_mutex* m_pMutex;
};

// ----------------------------------------------------------------
// Function:	FMutexReentrant
// Description: N/A
// ----------------------------------------------------------------
FMutexReentrant::FMutexReentrant()
{
	F_ASSERT_STATIC(sizeof(FMutexReentrantImpl) < sizeof(m_ImplData));
	FPlacementNew<FMutexReentrantImpl>(m_ImplData);
	GetImpl()->m_pMutex = SDL_CreateMutex();
}

// ----------------------------------------------------------------
// Function:	~FMutexReentrant
// Description: N/A
// ----------------------------------------------------------------
FMutexReentrant::~FMutexReentrant()
{
	SDL_DestroyMutex(GetImpl()->m_pMutex);
	GetImpl()->~FMutexReentrantImpl();
}

// ----------------------------------------------------------------
// Function:	Lock
// Description: N/A
// ----------------------------------------------------------------
void FMutexReentrant::Lock() const
{
	SDL_LockMutex(GetImpl()->m_pMutex);
}

// ----------------------------------------------------------------
// Function:	Unlock
// Description: N/A
// ----------------------------------------------------------------
void FMutexReentrant::Unlock() const
{
	SDL_UnlockMutex(GetImpl()->m_pMutex);
}

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

struct FConditionImpl
{
	SDL_cond* m_pCond;
};

// ----------------------------------------------------------------
// Function:	FCondition
// Description: N/A
// ----------------------------------------------------------------
FCondition::FCondition()
{
	F_ASSERT_STATIC(sizeof(FConditionImpl) < sizeof(m_ImplData));
	FPlacementNew<FConditionImpl>(m_ImplData);
	GetImpl()->m_pCond = SDL_CreateCond();
}

// ----------------------------------------------------------------
// Function:	~FCondition
// Description: N/A
// ----------------------------------------------------------------
FCondition::~FCondition()
{
	SDL_DestroyCond(GetImpl()->m_pCond);
	GetImpl()->~FConditionImpl();
}

// ----------------------------------------------------------------
// Function:	Wait
// Description: N/A
// ----------------------------------------------------------------
void FCondition::Wait(const FMutexReentrant& Mutex)
{
	SDL_CondWait(GetImpl()->m_pCond, Mutex.GetImpl()->m_pMutex);
}

// ----------------------------------------------------------------
// Function:	WaitTimeout
// Description: N/A
// ----------------------------------------------------------------
void FCondition::WaitTimeout(const FMutexReentrant& Mutex, int TimeoutMsec)
{
	SDL_CondWaitTimeout(GetImpl()->m_pCond, Mutex.GetImpl()->m_pMutex, TimeoutMsec);
}

// ----------------------------------------------------------------
// Function:	Signal
// Description: N/A
// ----------------------------------------------------------------
void FCondition::Signal()
{
	SDL_CondSignal(GetImpl()->m_pCond);
}

// ----------------------------------------------------------------
// Function:	Broadcast
// Description: N/A
// ----------------------------------------------------------------
void FCondition::Broadcast()
{
	SDL_CondBroadcast(GetImpl()->m_pCond);
}
