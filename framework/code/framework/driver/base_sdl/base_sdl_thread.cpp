// ----------------------------------------------------------------
// File: base_sdl_thread.cpp
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#include <SDL3/SDL.h>
#include <framework/base/concurrency/thread.h>

// ----------------------------------------------------------------
// Struct:		FThreadImpl
// Description:	N/A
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
// Description:	N/A
// ----------------------------------------------------------------
static int SDLThreadMain(void* pData)
{
	FThreadImpl* pThreadData = (FThreadImpl*)pData;

	// Initialize thread
	FCpu::Thread::DefaultInit();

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
// Description:	N/A
// ----------------------------------------------------------------
FThread::FThread() : m_bTerminate(false)
{
	F_ASSERT_STATIC(sizeof(FThreadImpl) < sizeof(m_aImplStorage));
	FPlacementNew<FThreadImpl>(m_aImplStorage);
	GetImpl()->m_pThread = this;
}

// ----------------------------------------------------------------
// Function:	~FThread
// Description:	N/A
// ----------------------------------------------------------------
FThread::~FThread()
{
	Terminate(true);
	GetImpl()->~FThreadImpl();
}

// ----------------------------------------------------------------
// Function:	Create
// Description:	N/A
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
// Description:	N/A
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
// Description:	N/A
// ----------------------------------------------------------------
void FThread::Terminate(bool bWait)
{
	m_bTerminate = true;

	if (bWait && GetImpl()->m_hThread != nullptr)
		Wait();
}
