// ----------------------------------------------------------------
// File: system.cpp
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#ifdef COMPILER_CL
#include <intrin.h>
#endif
#include <glfw/include/GL/glfw.h>

#include "system.h"

// ----------------------------------------------------------------
// Name:		GetNumLogicalProcessors
// Description: None
// ----------------------------------------------------------------
int NFramework::GetNumLogicalProcessors()
{
//#ifdef COMPILER_CL
//	int CPUInfo[4];
//	__cpuid(CPUInfo, 1);
//	return (CPUInfo[1] >> 16) & 0x7F;
//#else
//	return 1;
//#endif
	return glfwGetNumberOfProcessors();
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
// Name:		GetTime32
// Description: None
// ----------------------------------------------------------------
fp32 NFramework::GetTime32()
{
	return (fp32)glfwGetTime();
}

// ----------------------------------------------------------------
// Name:		GetTime64
// Description: None
// ----------------------------------------------------------------
fp64 NFramework::GetTime64()
{
	return (fp64)glfwGetTime();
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
void NFramework::DestroyThread(int hThread)
{
	glfwDestroyThread(hThread);
}

// ----------------------------------------------------------------
// Name:		WaitThread
// Description: None
// ----------------------------------------------------------------
void NFramework::WaitThread(int hThread)
{
	glfwWaitThread(hThread, GLFW_WAIT);
}

// ----------------------------------------------------------------
// Name:		IsThreadRunning
// Description: None
// ----------------------------------------------------------------
bool NFramework::IsThreadRunning(int hThread)
{
	return glfwWaitThread(hThread, GLFW_NOWAIT) == false;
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
	FW_ASSERT(Mutex != 0);
	return Mutex;
}

// ----------------------------------------------------------------
// Name:		DestroyMutex
// Description: None
// ----------------------------------------------------------------
void NFramework::DestroyMutex(int Mutex)
{
	FW_ASSERT(Mutex != 0);
	glfwDestroyMutex((GLFWmutex)Mutex);
}

// ----------------------------------------------------------------
// Name:		LockMutex
// Description: None
// ----------------------------------------------------------------
void NFramework::LockMutex(int Mutex)
{
	FW_ASSERT(Mutex != 0);
	glfwLockMutex((GLFWmutex)Mutex);
}

// ----------------------------------------------------------------
// Name:		UnlockMutex
// Description: None
// ----------------------------------------------------------------
void NFramework::UnlockMutex(int Mutex)
{
	FW_ASSERT(Mutex != 0);
	glfwUnlockMutex((GLFWmutex)Mutex);
}

// ----------------------------------------------------------------
// Name:		CMutex
// Description: None
// ----------------------------------------------------------------
NFramework::CMutex::CMutex()
{
	m_Mutex = CreateMutex();
	m_bOwner = true;
}

// ----------------------------------------------------------------
// Name:		CMutex
// Description: None
// ----------------------------------------------------------------
NFramework::CMutex::CMutex(int Mutex)
{
	m_Mutex = Mutex;
	m_bOwner = false;
}

// ----------------------------------------------------------------
// Name:		CMutex
// Description: None
// ----------------------------------------------------------------
NFramework::CMutex::CMutex(const CMutex &Mutex)
{
	m_Mutex = Mutex.GetMutexId();
	m_bOwner = false;
}

// ----------------------------------------------------------------
// Name:		~CMutex
// Description: None
// ----------------------------------------------------------------
NFramework::CMutex::~CMutex()
{
	if (m_bOwner)
		DestroyMutex(m_Mutex);
}

// ----------------------------------------------------------------
// Name:		Lock
// Description: None
// ----------------------------------------------------------------
void NFramework::CMutex::Lock()
{
	LockMutex(m_Mutex);
}

// ----------------------------------------------------------------
// Name:		Unlock
// Description: None
// ----------------------------------------------------------------
void NFramework::CMutex::Unlock()
{
	UnlockMutex(m_Mutex);
}
