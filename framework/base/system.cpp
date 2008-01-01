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
	return (int)glfwCreateMutex();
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
// Name:		CScopeMutex
// Description: None
// ----------------------------------------------------------------
NFramework::CScopeMutex::CScopeMutex(int Mutex) : m_Mutex(Mutex)
{
	LockMutex(m_Mutex);
}

// ----------------------------------------------------------------
// Name:		~CScopeMutex
// Description: None
// ----------------------------------------------------------------
NFramework::CScopeMutex::~CScopeMutex()
{
	UnlockMutex(m_Mutex);
}
