// ----------------------------------------------------------------
// File: gpu_resource_delete_queue.cpp
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#include "gpu_resource_delete_queue.h"
#include "gpu_resource.h"

// ----------------------------------------------------------------
// Function:	~FGpuResourceDeleteQueue
// Description:	N/A
// ----------------------------------------------------------------
FGpuResourceDeleteQueue::~FGpuResourceDeleteQueue()
{
	F_ASSERT_MSG(m_Queue.IsEmpty(), "GPU resource leak");
}

// ----------------------------------------------------------------
// Function:	Enqueue
// Description:	N/A
// ----------------------------------------------------------------
void FGpuResourceDeleteQueue::Enqueue(FGpuResource* pResource, uint64 SubmitID)
{
	LEntry Entry;
	Entry.m_pResource = pResource;
	Entry.m_SubmitID = SubmitID;
	m_Mutex.Lock();
	m_Queue.PushBack(Entry);
	m_Mutex.Unlock();
}

// ----------------------------------------------------------------
// Function:	Flush
// Description:	N/A
// ----------------------------------------------------------------
void FGpuResourceDeleteQueue::Flush(uint64 CompletedID)
{
	while (true)
	{
		// Releasing the lock before destruction allows cascading
		m_Mutex.Lock();
		FGpuResource* pToDelete = nullptr;
		for (int i = m_Queue.GetNum(); i--;)
		{
			if (CompletedID >= m_Queue[i].m_SubmitID)
			{
				pToDelete = m_Queue[i].m_pResource;
				m_Queue.RemoveAtSwap(i);
				break;
			}
		}
		m_Mutex.Unlock();

		if (pToDelete == nullptr)
			break;

		FGpuResource::Destroy(pToDelete);
	}
}
