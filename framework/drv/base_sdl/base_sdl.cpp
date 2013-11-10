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
int FSystem::ThreadGetCallingHandle()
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
// Class:		FThreadPrivateData
// Description: N/A
// ----------------------------------------------------------------
struct FThreadPrivateData
{
	FThreadPrivateData() : m_hThread(nullptr) { }
	~FThreadPrivateData() { }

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
	FThreadPrivateData* pThreadData = (FThreadPrivateData*)pData;
	pThreadData->m_pfnFunc(pThreadData->m_pThread, pThreadData->m_pUserData);
	return 0;
}

// ----------------------------------------------------------------
// Function:	FThread
// Description: N/A
// ----------------------------------------------------------------
FThread::FThread() : m_bTerminate(false)
{
	F_ASSERT(sizeof(FThreadPrivateData) < sizeof(FThread::m_PrivateStorage));
	m_pPrivateData = FPlacementNew (m_PrivateStorage) FThreadPrivateData;
	F_ASSUME(m_pPrivateData != nullptr);
	m_pPrivateData->m_pThread = this;
}

// ----------------------------------------------------------------
// Function:	~FThread
// Description: N/A
// ----------------------------------------------------------------
FThread::~FThread()
{
	Terminate();
}

// ----------------------------------------------------------------
// Function:	Create
// Description: N/A
// ----------------------------------------------------------------
void FThread::Create(const char* pName, LThreadFunc pfnFunc, void* pUserData)
{
	F_ASSERT(m_pPrivateData->m_hThread == nullptr);
	m_pPrivateData->m_pfnFunc = pfnFunc;
	m_pPrivateData->m_pUserData = pUserData;
	m_pPrivateData->m_hThread = SDL_CreateThread(SDLThreadMain, pName, m_pPrivateData);
}

// ----------------------------------------------------------------
// Function:	Wait
// Description: N/A
// ----------------------------------------------------------------
void FThread::Wait()
{
	F_ASSERT(m_pPrivateData->m_hThread != nullptr);
	SDL_WaitThread(m_pPrivateData->m_hThread, nullptr);
	m_pPrivateData->m_hThread = nullptr;
}

// ----------------------------------------------------------------
// Function:	Terminate
// Description: N/A
// ----------------------------------------------------------------
void FThread::Terminate()
{
	m_bTerminate = true;

	if (m_pPrivateData->m_hThread != nullptr)
		Wait();
}

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

// ----------------------------------------------------------------
// Function:	FMutexReentrant
// Description: N/A
// ----------------------------------------------------------------
FMutexReentrant::FMutexReentrant()
{
	m_hHandle = SDL_CreateMutex();
}

// ----------------------------------------------------------------
// Function:	~FMutexReentrant
// Description: N/A
// ----------------------------------------------------------------
FMutexReentrant::~FMutexReentrant()
{
	SDL_DestroyMutex((SDL_mutex*)m_hHandle);
	m_hHandle = nullptr;
}

// ----------------------------------------------------------------
// Function:	Lock
// Description: N/A
// ----------------------------------------------------------------
void FMutexReentrant::Lock() const
{
	SDL_LockMutex((SDL_mutex*)m_hHandle);
}

// ----------------------------------------------------------------
// Function:	Unlock
// Description: N/A
// ----------------------------------------------------------------
void FMutexReentrant::Unlock() const
{
	SDL_UnlockMutex((SDL_mutex*)m_hHandle);
}

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

// ----------------------------------------------------------------
// Function:	FCondition
// Description: N/A
// ----------------------------------------------------------------
FCondition::FCondition()
{
	m_hHandle = SDL_CreateCond();
}

// ----------------------------------------------------------------
// Function:	~FCondition
// Description: N/A
// ----------------------------------------------------------------
FCondition::~FCondition()
{
	SDL_DestroyCond((SDL_cond*)m_hHandle);
}

// ----------------------------------------------------------------
// Function:	Wait
// Description: N/A
// ----------------------------------------------------------------
void FCondition::Wait(const FMutexReentrant& Mutex)
{
	SDL_CondWait((SDL_cond*)m_hHandle, (SDL_mutex*)Mutex.m_hHandle);
}

// ----------------------------------------------------------------
// Function:	Signal
// Description: N/A
// ----------------------------------------------------------------
void FCondition::Signal()
{
	SDL_CondSignal((SDL_cond*)m_hHandle);
}

// ----------------------------------------------------------------
// Function:	Broadcast
// Description: N/A
// ----------------------------------------------------------------
void FCondition::Broadcast()
{
	SDL_CondBroadcast((SDL_cond*)m_hHandle);
}
