// ----------------------------------------------------------------
// File: gpu_thread.cpp
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#include "gpu_context.h"
#include "gpu_thread.h"

// ----------------------------------------------------------------
// Function:	FGpuThread
// Description: N/A
// ----------------------------------------------------------------
FGpuThread::FGpuThread()
{
	m_bQueueEmpty = false;
}

// ----------------------------------------------------------------
// Function:	~FGpuThread
// Description: N/A
// ----------------------------------------------------------------
FGpuThread::~FGpuThread()
{
	Terminate();
}

// ----------------------------------------------------------------
// Function:	Create
// Description: N/A
// ----------------------------------------------------------------
void FGpuThread::Create()
{
	FThread::Create("GPU Dispatch");
}

// ----------------------------------------------------------------
// Function:	Submit
// Description: N/A
// ----------------------------------------------------------------
void FGpuThread::Submit(FGpuContext* pContext, const FGpuCommandBufferDesc* pCommandBufferDesc)
{
	F_ASSERT(!IsTerminating());
	F_ASSERT((pContext && pCommandBufferDesc) || (!pContext && !pCommandBufferDesc));

	LSubmitInfo SubmitInfo;
	SubmitInfo.m_pContext = pContext;
	SubmitInfo.m_pCommandBufferDesc = pCommandBufferDesc;

	m_QueueMutex.Lock();
	m_bQueueEmpty = false;
	m_Queue.Store(SubmitInfo);
	m_QueueNotEmpty.Signal();
	m_QueueMutex.Unlock();
}

// ----------------------------------------------------------------
// Function:	ReloadPrograms
// Description: N/A
// ----------------------------------------------------------------
void FGpuThread::ReloadPrograms(FGpuContext* pContext)
{
	// TODO: Reload programs for the correct context
	m_bReloadPrograms = true;
}

// ----------------------------------------------------------------
// Function:	Wait
// Description: N/A
// ----------------------------------------------------------------
void FGpuThread::Wait()
{
	m_QueueMutex.Lock();

	if (!m_bQueueEmpty)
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

	SubmitInfo.m_pContext = nullptr;
	SubmitInfo.m_pCommandBufferDesc = nullptr;

	while (true)
	{
		// Get next submit or wait until available
		m_QueueMutex.Lock();

		while (!IsTerminating() && !m_Queue.Load(SubmitInfo))
		{
			// Signal that the queue is empty
			m_bQueueEmpty = true;
			m_QueueEmpty.Signal();

			// Wait until queue is non-empty again
			m_QueueNotEmpty.Wait(m_QueueMutex);
		}

		m_QueueMutex.Unlock();

		// Exit if terminating
		if (IsTerminating())
			break;

		// Check for null context which is used for deactivating the active context
		if (SubmitInfo.m_pContext == nullptr)
		{
			if (pActiveContext)
			{
				pActiveContext->Deactivate();
				pActiveContext = nullptr;
			}
			continue;
		}

		// Switch context
		if (pActiveContext != SubmitInfo.m_pContext)
		{
			pActiveContext = SubmitInfo.m_pContext;
			pActiveContext->Activate();
		}

		// Dispatch commands
		pActiveContext->Dispatch(*SubmitInfo.m_pCommandBufferDesc);

		// Reload programs
		if (m_bReloadPrograms)
		{
			pActiveContext->ReloadPrograms();
			m_bReloadPrograms = false;
		}
	}
}
