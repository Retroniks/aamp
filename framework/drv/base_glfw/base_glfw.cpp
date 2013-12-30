// ----------------------------------------------------------------
// File: base_glfw.cpp
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#include <sdk/glfw/include/GL/glfw.h>
#include <framework/base/sys/sys.h>
#include <framework/base/conc/mutex.h>					5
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
int64 FSystem::ThreadGetCallingHandle()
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
// Class:		FThreadImpl
// Description: N/A
// ----------------------------------------------------------------
struct FThreadImpl
{
	FThreadImpl() : m_hThread(-1) { }
	~FThreadImpl() { }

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
	FThreadImpl* pThreadData = (FThreadImpl*)pData;
	pThreadData->m_pfnFunc(pThreadData->m_pThread, pThreadData->m_pUserData);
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
	F_ASSERT(GetImpl()->m_hThread == -1);
	GetImpl()->m_pfnFunc = pfnFunc;
	GetImpl()->m_pUserData = pUserData;
	GetImpl()->m_hThread = glfwCreateThread(GLFWThreadMain, GetImpl());
}

// ----------------------------------------------------------------
// Function:	Wait
// Description: N/A
// ----------------------------------------------------------------
void FThread::Wait()
{
	F_ASSERT(GetImpl()->m_hThread != -1);
	glfwWaitThread(GetImpl()->m_hThread, GLFW_WAIT);
	glfwDestroyThread(GetImpl()->m_hThread);
	GetImpl()->m_hThread = -1;
}

// ----------------------------------------------------------------
// Function:	Terminate
// Description: N/A
// ----------------------------------------------------------------
void FThread::Terminate()
{
	m_bTerminate = true;

	if (GetImpl()->m_hThread != -1)
		Wait();
}

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

struct FMutexReentrantImpl
{
	GLFWmutex m_hMutex;
};

// ----------------------------------------------------------------
// Function:	FMutexReentrant
// Description: N/A
// ----------------------------------------------------------------
FMutexReentrant::FMutexReentrant()
{
	F_ASSERT_STATIC(sizeof(FMutexReentrantImpl) < sizeof(m_ImplData));
	FPlacementNew<FMutexReentrantImpl>(m_ImplData);
	GetImpl()->m_hMutex = glfwCreateMutex();
	F_ASSERT(GetImpl()->m_hMutex != 0);
}

// ----------------------------------------------------------------
// Function:	~FMutexReentrant
// Description: N/A
// ----------------------------------------------------------------
FMutexReentrant::~FMutexReentrant()
{
	glfwDestroyMutex(GetImpl()->m_hMutex);
	GetImpl()->~FMutexReentrantImpl();
}

// ----------------------------------------------------------------
// Function:	Lock
// Description: N/A
// ----------------------------------------------------------------
void FMutexReentrant::Lock() const
{
	glfwLockMutex(GetImpl()->m_hMutex);
}

// ----------------------------------------------------------------
// Function:	Unlock
// Description: N/A
// ----------------------------------------------------------------
void FMutexReentrant::Unlock() const
{
	glfwUnlockMutex(GetImpl()->m_hMutex);
}

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

struct FConditionImpl
{
	GLFWmutex m_hCond;
};

// ----------------------------------------------------------------
// Function:	FCondition
// Description: N/A
// ----------------------------------------------------------------
FCondition::FCondition()
{
	F_ASSERT_STATIC(sizeof(FConditionImpl) < sizeof(m_ImplData));
	FPlacementNew<FConditionImpl>(m_ImplData);
	GetImpl()->m_hCond = glfwCreateCond();
}

// ----------------------------------------------------------------
// Function:	~FCondition
// Description: N/A
// ----------------------------------------------------------------
FCondition::~FCondition()
{
	glfwDestroyCond(GetImpl()->m_hCond);
	GetImpl()->~FConditionImpl();
}

// ----------------------------------------------------------------
// Function:	Wait
// Description: N/A
// ----------------------------------------------------------------
void FCondition::Wait(const FMutexReentrant& Mutex)
{
	glfwWaitCond(GetImpl()->m_hCond, Mutex.GetImpl()->m_hMutex, GLFW_INFINITY);
}

// ----------------------------------------------------------------
// Function:	WaitTimeout
// Description: N/A
// ----------------------------------------------------------------
void FCondition::WaitTimeout(const FMutexReentrant& Mutex, int TimeoutMsec)
{
	glfwWaitCond(GetImpl()->m_hCond, Mutex.GetImpl()->m_hMutex, TimeoutMsec * 0.001);
}

// ----------------------------------------------------------------
// Function:	Signal
// Description: N/A
// ----------------------------------------------------------------
void FCondition::Signal()
{
	glfwSignalCond(GetImpl()->m_hCond);
}

// ----------------------------------------------------------------
// Function:	Broadcast
// Description: N/A
// ----------------------------------------------------------------
void FCondition::Broadcast()
{
	glfwBroadcastCond(GetImpl()->m_hCond);
}
