// ----------------------------------------------------------------
// File: system.cpp
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#include <glfw/include/GL/glfw.h>

#include "system.h"

// ----------------------------------------------------------------
// Name:		Breakpoint
// Description: Breaks in to the debugger
// ----------------------------------------------------------------
void NFramework::Breakpoint()
{
#if defined(COMPILER_CL)
	__asm int 0x3
#else
	*((int*)0x0) = 0;
#endif
}

// ----------------------------------------------------------------
// Name:		Sleep
// Description: None
// ----------------------------------------------------------------
void NFramework::Sleep(fp32 Seconds)
{
	glfwSleep((fp64)Seconds);
}

// ----------------------------------------------------------------
// Name:		GetTime
// Description: None
// ----------------------------------------------------------------
fp32 NFramework::GetTime()
{
	return (fp32)glfwGetTime();
}

// ----------------------------------------------------------------
// Name:		CreateThread
// Description: None
// ----------------------------------------------------------------
int NFramework::CreateThread(ThreadFunc pfnFunc, void *pData)
{
	return glfwCreateThread(pfnFunc, pData);
}

// ----------------------------------------------------------------
// Name:		DestroyThread
// Description: None
// ----------------------------------------------------------------
void NFramework::DestroyThread(int Thread)
{
	glfwDestroyThread(Thread);
}

// ----------------------------------------------------------------
// Name:		WaitThread
// Description: None
// ----------------------------------------------------------------
void NFramework::WaitThread(int Thread)
{
	glfwWaitThread(Thread, GLFW_WAIT);
}

// ----------------------------------------------------------------
// Name:		GetThread
// Description: None
// ----------------------------------------------------------------
int NFramework::GetThread()
{
	return glfwGetThreadID();
}

// ----------------------------------------------------------------
// Name:		CreateMutex
// Description: None
// ----------------------------------------------------------------
int NFramework::CreateMutex()
{
	int Mutex = (int)glfwCreateMutex();
	Assert(Mutex != 0);
	return Mutex;
}

// ----------------------------------------------------------------
// Name:		DestroyMutex
// Description: None
// ----------------------------------------------------------------
void NFramework::DestroyMutex(int Mutex)
{
	Assert(Mutex != 0);
	glfwDestroyMutex((GLFWmutex)Mutex);
}

// ----------------------------------------------------------------
// Name:		LockMutex
// Description: None
// ----------------------------------------------------------------
void NFramework::LockMutex(int Mutex)
{
	Assert(Mutex != 0);
	glfwLockMutex((GLFWmutex)Mutex);
}

// ----------------------------------------------------------------
// Name:		UnlockMutex
// Description: None
// ----------------------------------------------------------------
void NFramework::UnlockMutex(int Mutex)
{
	Assert(Mutex != 0);
	glfwUnlockMutex((GLFWmutex)Mutex);
}

// ----------------------------------------------------------------
// Name:		CSpinlock
// Description: None
// ----------------------------------------------------------------
NFramework::CSpinlock::CSpinlock()
{
	m_Mutex = CreateMutex();
}

// ----------------------------------------------------------------
// Name:		~CSpinlock
// Description: None
// ----------------------------------------------------------------
NFramework::CSpinlock::~CSpinlock()
{
	DestroyMutex(m_Mutex);
}

// ----------------------------------------------------------------
// Name:		Lock
// Description: None
// ----------------------------------------------------------------
void NFramework::CSpinlock::Lock()
{
	LockMutex(m_Mutex);
}

// ----------------------------------------------------------------
// Name:		Unlock
// Description: None
// ----------------------------------------------------------------
void NFramework::CSpinlock::Unlock()
{
	UnlockMutex(m_Mutex);
}
