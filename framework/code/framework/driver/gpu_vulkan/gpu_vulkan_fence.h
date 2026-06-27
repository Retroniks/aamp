// ----------------------------------------------------------------
// File: gpu_vulkan_fence.h
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#pragma once

#include <framework/graphics/gpu/gpu_fence.h>

class FGpuContext_Vulkan;

// ----------------------------------------------------------------
// Class:		FGpuFence_Vulkan
// Description:	Fence implemented as a timeline semaphore value snapshot
// ----------------------------------------------------------------
class FGpuFence_Vulkan : public FGpuFence
{
public:
	// Captures the given timeline semaphore value as the wait target
	FGpuFence_Vulkan(FGpuContext_Vulkan* pContext, uint64 TimelineValue);

	// Returns true if the GPU has completed work up to the captured timeline value
	virtual bool Query() const override final;
	// Block until the GPU has completed work up to the captured timeline value
	virtual void Wait() override final;
	// Release this fence object
	virtual void Destroy() override final;

private:
	FGpuContext_Vulkan* m_pContext = nullptr;
	uint64 m_TimelineValue = 0;
};
