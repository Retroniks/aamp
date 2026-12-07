// ----------------------------------------------------------------
// File: gpu_vulkan_fence.cpp
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#include "gpu_vulkan_fence.h"
#include "gpu_vulkan_context.h"

// ----------------------------------------------------------------
// Function:	FGpuFence_Vulkan
// Description:	N/A
// ----------------------------------------------------------------
FGpuFence_Vulkan::FGpuFence_Vulkan(FGpuContext_Vulkan* pContext, uint64 TimelineValue)
	: m_pContext(pContext)
	, m_TimelineValue(TimelineValue)
{
}

// ----------------------------------------------------------------
// Function:	Query
// Description:	Returns true if the GPU has completed up to the captured timeline value
// ----------------------------------------------------------------
bool FGpuFence_Vulkan::Query() const
{
	return m_pContext->GetLastCompletedId() >= m_TimelineValue;
}

// ----------------------------------------------------------------
// Function:	Wait
// Description:	Block until the GPU has completed up to the captured timeline value
// ----------------------------------------------------------------
void FGpuFence_Vulkan::Wait()
{
	if (Query())
		return;

	VkSemaphoreWaitInfo WaitInfo{};
	WaitInfo.sType = VK_STRUCTURE_TYPE_SEMAPHORE_WAIT_INFO;
	WaitInfo.semaphoreCount = 1;
	WaitInfo.pSemaphores = &m_pContext->GetTimelineSemaphore();
	WaitInfo.pValues = &m_TimelineValue;

	if (vkWaitSemaphores(m_pContext->GetDevice(), &WaitInfo, UINT64_MAX) == VK_ERROR_DEVICE_LOST)
		m_pContext->SetDeviceLost("vkWaitSemaphores");
}

// ----------------------------------------------------------------
// Function:	Destroy
// Description:	Delete this fence object
// ----------------------------------------------------------------
void FGpuFence_Vulkan::Destroy()
{
	delete this;
}
