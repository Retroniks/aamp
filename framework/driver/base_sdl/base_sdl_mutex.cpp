// ----------------------------------------------------------------
// File: base_sdl_mutex.cpp
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#include <SDL3/SDL.h>
#include <framework/base/concurrency/mutex.h>

// ----------------------------------------------------------------
// Struct:		FMutexImpl
// Description:	N/A
// ----------------------------------------------------------------
struct FMutexImpl
{
	SDL_Mutex* m_pMutex;
};

// ----------------------------------------------------------------
// Function:	FMutex
// Description:	N/A
// ----------------------------------------------------------------
FMutex::FMutex()
{
	F_ASSERT_STATIC(sizeof(FMutexImpl) < sizeof(m_aImplStorage));
	FPlacementNew<FMutexImpl>(m_aImplStorage);
	GetImpl()->m_pMutex = SDL_CreateMutex();
}

// ----------------------------------------------------------------
// Function:	~FMutex
// Description:	N/A
// ----------------------------------------------------------------
FMutex::~FMutex()
{
	SDL_DestroyMutex(GetImpl()->m_pMutex);
	GetImpl()->~FMutexImpl();
}

// ----------------------------------------------------------------
// Function:	Lock
// Description:	N/A
// ----------------------------------------------------------------
void FMutex::Lock() const
{
	SDL_LockMutex(GetImpl()->m_pMutex);
}

// ----------------------------------------------------------------
// Function:	TryLock
// Description:	N/A
// ----------------------------------------------------------------
bool FMutex::TryLock() const
{
	return SDL_TryLockMutex(GetImpl()->m_pMutex) == 0;
}

// ----------------------------------------------------------------
// Function:	Unlock
// Description:	N/A
// ----------------------------------------------------------------
void FMutex::Unlock() const
{
	SDL_UnlockMutex(GetImpl()->m_pMutex);
}

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

// ----------------------------------------------------------------
// Struct:		FConditionImpl
// Description:	N/A
// ----------------------------------------------------------------
struct FConditionImpl
{
	SDL_Condition* m_pCond;
};

// ----------------------------------------------------------------
// Function:	FCondition
// Description:	N/A
// ----------------------------------------------------------------
FCondition::FCondition()
{
	F_ASSERT_STATIC(sizeof(FConditionImpl) < sizeof(m_aImplStorage));
	FPlacementNew<FConditionImpl>(m_aImplStorage);
	GetImpl()->m_pCond = SDL_CreateCondition();
}

// ----------------------------------------------------------------
// Function:	~FCondition
// Description:	N/A
// ----------------------------------------------------------------
FCondition::~FCondition()
{
	SDL_DestroyCondition(GetImpl()->m_pCond);
	GetImpl()->~FConditionImpl();
}

// ----------------------------------------------------------------
// Function:	Wait
// Description:	N/A
// ----------------------------------------------------------------
void FCondition::Wait(const FMutex& Mutex)
{
	SDL_WaitCondition(GetImpl()->m_pCond, Mutex.GetImpl()->m_pMutex);
}

// ----------------------------------------------------------------
// Function:	WaitTimeout
// Description:	N/A
// ----------------------------------------------------------------
void FCondition::WaitTimeout(const FMutex& Mutex, int TimeoutMsec)
{
	SDL_WaitConditionTimeout(GetImpl()->m_pCond, Mutex.GetImpl()->m_pMutex, TimeoutMsec);
}

// ----------------------------------------------------------------
// Function:	Signal
// Description:	N/A
// ----------------------------------------------------------------
void FCondition::Signal()
{
	SDL_SignalCondition(GetImpl()->m_pCond);
}

// ----------------------------------------------------------------
// Function:	Broadcast
// Description:	N/A
// ----------------------------------------------------------------
void FCondition::Broadcast()
{
	SDL_BroadcastCondition(GetImpl()->m_pCond);
}
