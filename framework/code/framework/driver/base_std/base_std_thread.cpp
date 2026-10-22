// ----------------------------------------------------------------
// File: base_std_thread.cpp
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#include <thread>

#include <framework/base/concurrency/thread.h>

// ----------------------------------------------------------------
// Class:		FThreadImpl
// Description:	N/A
// ----------------------------------------------------------------
struct FThreadImpl
{
	std::thread m_StdThread;
};

// ----------------------------------------------------------------
// Function:	StdThreadEntry
// Description:	N/A
// ----------------------------------------------------------------
static void StdThreadEntry(FThread::LThreadFunc pfnFunc, FThread* pThread, void* pUserData)
{
	// Initialize thread
	FCpu::Thread::DefaultInit();

	// Call entry function
	pfnFunc(pThread, pUserData);
}

// ----------------------------------------------------------------
// Function:	FThread
// Description:	N/A
// ----------------------------------------------------------------
FThread::FThread() : m_bTerminate(false)
{
	F_ASSERT_STATIC(sizeof(FThreadImpl) < sizeof(m_aImplStorage));
	FPlacementNew<FThreadImpl>(m_aImplStorage);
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
void FThread::Create(const char* /*pName*/, LThreadFunc pfnFunc, void* pUserData, LPriority /*Priority*/)
{
	GetImpl()->m_StdThread = std::thread(StdThreadEntry, pfnFunc, this, pUserData);
}

// ----------------------------------------------------------------
// Function:	Wait
// Description:	N/A
// ----------------------------------------------------------------
void FThread::Wait()
{
	if (GetImpl()->m_StdThread.joinable())
		GetImpl()->m_StdThread.join();
}

// ----------------------------------------------------------------
// Function:	Terminate
// Description:	N/A
// ----------------------------------------------------------------
void FThread::Terminate(bool bWait)
{
	m_bTerminate = true;

	if (bWait)
		Wait();
}
