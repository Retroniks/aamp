// ----------------------------------------------------------------
// File: gpu_resource.cpp
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#include "gpu_resource.h"
#include "gpu_context.h"

// ----------------------------------------------------------------
// Function:	Delete
// Description: N/A
// ----------------------------------------------------------------
void FGpuResource::Delete()
{
	FGpuResourceDeferredDelete::GetInstance().Add(this);
}

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

// ----------------------------------------------------------------
// Function:	~FGpuResourceDeferredDelete
// Description: N/A
// ----------------------------------------------------------------
FGpuResourceDeferredDelete::~FGpuResourceDeferredDelete()
{
	// This will clean-up unreferenced resources
	Update(nullptr, true);

	F_ASSERT_MSG(m_DeferredDelete.IsEmpty(), "GPU resource leak");
}

// ----------------------------------------------------------------
// Function:	Add
// Description: N/A
// ----------------------------------------------------------------
void FGpuResourceDeferredDelete::Add(FGpuResource* pResource)
{
	LDeferredDelete DeferredDelete;
	DeferredDelete.m_pResource = pResource;
	DeferredDelete.m_nKeepAliveFrames = 2;

	m_Mutex.Lock();
	m_DeferredDelete.PushBack(DeferredDelete);
	m_Mutex.Unlock();
}

// ----------------------------------------------------------------
// Function:	Update
// Description: N/A
// ----------------------------------------------------------------
void FGpuResourceDeferredDelete::Update(FGpuContext* pActiveContext, bool bOnContextDestroy)
{
	m_Mutex.Lock();

	for (int i = 0; i < m_DeferredDelete.GetNum(); i++)
	{
		FGpuApiResource* pApiResource = m_DeferredDelete[i].m_pResource->GetApiResource();

		if (pApiResource == nullptr || pApiResource->GetContext() == pActiveContext)
		{
			if (bOnContextDestroy || --m_DeferredDelete[i].m_nKeepAliveFrames <= 0)
			{
				// Free resource using the global delete operator
				::delete m_DeferredDelete[i].m_pResource;
				// Remove from array
				m_DeferredDelete.RemoveAtSwap(i--);
			}
		}
	}

	m_Mutex.Unlock();
}

// ----------------------------------------------------------------
// Function:	GetInstance
// Description: N/A
// ----------------------------------------------------------------
FGpuResourceDeferredDelete& FGpuResourceDeferredDelete::GetInstance()
{
	static FGpuResourceDeferredDelete Queue;
	return Queue;
}
