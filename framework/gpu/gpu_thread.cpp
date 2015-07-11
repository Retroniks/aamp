// ----------------------------------------------------------------
// File: gpu_thread.cpp
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#include "gpu_context.h"
#include "gpu_thread.h"

// ----------------------------------------------------------------
// Function:	Create
// Description: N/A
// ----------------------------------------------------------------
void FGpuThread::Create()
{
	FThread::Create("GPU Submit");
}

// ----------------------------------------------------------------
// Function:	Submit
// Description: N/A
// ----------------------------------------------------------------
void FGpuThread::Submit(FGpuContext* pContext, const FGpuCommandBufferDesc* pCommandBufferDesc)
{
	F_ASSERT(!IsTerminating());

	LSubmitInfo SubmitInfo;
	SubmitInfo.m_pContext = pContext;
	SubmitInfo.m_pCommandBufferDesc = pCommandBufferDesc;

	m_QueueMutex.Lock();
	m_Queue.Put(SubmitInfo);
	m_QueueNotEmpty.Signal();
	m_QueueMutex.Unlock();
}

// ----------------------------------------------------------------
// Function:	Wait
// Description: N/A
// ----------------------------------------------------------------
void FGpuThread::Wait()
{
	m_QueueMutex.Lock();
	if (!m_Queue.IsEmpty())
		m_QueueEmpty.Wait(m_QueueMutex);
	m_QueueMutex.Unlock();
}

// ----------------------------------------------------------------
// Function:	Terminate
// Description: N/A
// ----------------------------------------------------------------
void FGpuThread::Terminate()
{
	FThread::Terminate(false);

	// Wake thread
	m_QueueMutex.Lock();
	m_QueueNotEmpty.Signal();
	m_QueueMutex.Unlock();
	
	FThread::Wait();
}

// ----------------------------------------------------------------
// Function:	VirtualEntry
// Description: N/A
// ----------------------------------------------------------------
void FGpuThread::VirtualEntry()
{
	LSubmitInfo SubmitInfo;
	FGpuContext* pActiveContext = nullptr;

	while (true)
	{
		// Get next submit data or Wait until available
		m_QueueMutex.Lock();
		while (!IsTerminating() && !m_Queue.Get(SubmitInfo))
		{
			// Signal that the queue is empty
			m_QueueEmpty.Signal();
			// Wait until queue is non-empty again
			m_QueueNotEmpty.Wait(m_QueueMutex);
		}
		m_QueueMutex.Unlock();

		// Exit if terminating
		if (IsTerminating())
			break;

		// Switch context
		if (pActiveContext != SubmitInfo.m_pContext)
		{
			pActiveContext = SubmitInfo.m_pContext;
			pActiveContext->Activate();
		}

		// Submit commands
		pActiveContext->Submit(*SubmitInfo.m_pCommandBufferDesc);
	}
}
