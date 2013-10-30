// ----------------------------------------------------------------
// File: base_glfw.cpp
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#ifdef F_PLATFORM_GLFW

#include <sdk/glfw/include/GL/glfw.h>
#include <framework/base/sys/sys.h>
#include <framework/base/conc/mutex.h>
#include <framework/base/conc/thread.h>

// ----------------------------------------------------------------
// Function:	PlatformInitialize
// Description: N/A
// ----------------------------------------------------------------
void FSystem::PlatformInitialize()
{
	// Initialize glfw
	glfwInit();
}

// ----------------------------------------------------------------
// Function:	PlatformInitialize2
// Description: N/A
// ----------------------------------------------------------------
void FSystem::PlatformInitialize2()
{
	// Retrieve system info
	m_SystemInfo->m_nHardwareThreads = glfwGetNumberOfProcessors();
}

// ----------------------------------------------------------------
// Function:	PlatformFinalize
// Description: N/A
// ----------------------------------------------------------------
void FSystem::PlatformFinalize()
{
	// Terminate glfw
	glfwTerminate();
}

// ----------------------------------------------------------------
// Function:	ThreadSleep
// Description: N/A
// ----------------------------------------------------------------
void FSystem::ThreadSleep(fp32 Seconds)
{
	glfwSleep(Seconds);
}

// ----------------------------------------------------------------
// Function:	ThreadYield
// Description: N/A
// ----------------------------------------------------------------
void FSystem::ThreadYield()
{
	glfwSleep(0); // FIXME: Not a proper solution
}

// ----------------------------------------------------------------
// Function:	ThreadGetCallingHandle
// Description: N/A
// ----------------------------------------------------------------
int FSystem::ThreadGetCallingHandle()
{
	return glfwGetThreadID();
}

// ----------------------------------------------------------------
// Function:	GetTime
// Description: N/A
// ----------------------------------------------------------------
FTime FSystem::GetTime()
{
	return glfwGetTime();
}

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

// ----------------------------------------------------------------
// Class:		FThreadPrivateData
// Description: N/A
// ----------------------------------------------------------------
struct FThreadPrivateData
{
	FThreadPrivateData() : m_hThread(-1) { }
	~FThreadPrivateData() { }

	GLFWthread m_hThread;
	FThread::LThreadFunc m_pfnFunc;
	FThread* m_pThread;
	void* m_pUserData;
};

// ----------------------------------------------------------------
// Function:	GLFWThreadMain
// Description: N/A
// ----------------------------------------------------------------
static void GLFWThreadMain(void* pData)
{
	FThreadPrivateData* pThreadData = (FThreadPrivateData*)pData;
	pThreadData->m_pfnFunc(pThreadData->m_pThread, pThreadData->m_pUserData);
}

// ----------------------------------------------------------------
// Function:	FThread
// Description: N/A
// ----------------------------------------------------------------
FThread::FThread() : m_bTerminate(false)
{
	F_ASSERT(sizeof(FThreadPrivateData) < sizeof(FThread::m_PrivateStorage));
	m_pPrivateData = FPlacementNew (m_PrivateStorage) FThreadPrivateData;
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
	F_ASSERT(m_pPrivateData->m_hThread == -1);
	m_pPrivateData->m_pfnFunc = pfnFunc;
	m_pPrivateData->m_pUserData = pUserData;
	m_pPrivateData->m_hThread = glfwCreateThread(GLFWThreadMain, m_pPrivateData);
}

// ----------------------------------------------------------------
// Function:	Wait
// Description: N/A
// ----------------------------------------------------------------
void FThread::Wait()
{
	F_ASSERT(m_pPrivateData->m_hThread != -1);
	glfwWaitThread(m_pPrivateData->m_hThread, GLFW_WAIT);
	glfwDestroyThread(m_pPrivateData->m_hThread);
	m_pPrivateData->m_hThread = -1;
}

// ----------------------------------------------------------------
// Function:	Terminate
// Description: N/A
// ----------------------------------------------------------------
void FThread::Terminate()
{
	m_bTerminate = true;

	if (m_pPrivateData->m_hThread != -1)
		Wait();
}

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

// ----------------------------------------------------------------
// Function:	FMutexReentrant
// Description: N/A
// ----------------------------------------------------------------
FMutexReentrant::FMutexReentrant()
{
	m_hHandle = glfwCreateMutex();
	F_ASSERT(m_hHandle != 0);
}

// ----------------------------------------------------------------
// Function:	~FMutexReentrant
// Description: N/A
// ----------------------------------------------------------------
FMutexReentrant::~FMutexReentrant()
{
	glfwDestroyMutex(m_hHandle);
	m_hHandle = 0;
}

// ----------------------------------------------------------------
// Function:	Lock
// Description: N/A
// ----------------------------------------------------------------
void FMutexReentrant::Lock() const
{
	if (m_hHandle)
		glfwLockMutex(m_hHandle);
}

// ----------------------------------------------------------------
// Function:	Unlock
// Description: N/A
// ----------------------------------------------------------------
void FMutexReentrant::Unlock() const
{
	if (m_hHandle)
		glfwUnlockMutex(m_hHandle);
}

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

// ----------------------------------------------------------------
// Function:	FCondition
// Description: N/A
// ----------------------------------------------------------------
FCondition::FCondition()
{
	m_hHandle = glfwCreateCond();
}

// ----------------------------------------------------------------
// Function:	~FCondition
// Description: N/A
// ----------------------------------------------------------------
FCondition::~FCondition()
{
	glfwDestroyCond(m_hHandle);
}

// ----------------------------------------------------------------
// Function:	Wait
// Description: N/A
// ----------------------------------------------------------------
void FCondition::Wait(const FMutexReentrant& Mutex)
{
	glfwWaitCond(m_hHandle, Mutex.m_hHandle, GLFW_INFINITY);
}

// ----------------------------------------------------------------
// Function:	Signal
// Description: N/A
// ----------------------------------------------------------------
void FCondition::Signal()
{
	glfwSignalCond(m_hHandle);
}

// ----------------------------------------------------------------
// Function:	Broadcast
// Description: N/A
// ----------------------------------------------------------------
void FCondition::Broadcast()
{
	glfwBroadcastCond(m_hHandle);
}

#endif
