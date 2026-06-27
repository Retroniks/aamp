// ----------------------------------------------------------------
// File: gpu_fence.h
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#pragma once

#include "gpu_resource.h"

// ----------------------------------------------------------------
// Class:		FGpuFence
// Description:	Synchronization primitive for tracking when a
//				submitted command has completed on the GPU
// ----------------------------------------------------------------
class FGpuFence : public FGpuNativeResource
{
public:
	// Returns true if the GPU has signalled this fence (work is complete)
	virtual bool Query() const pure;
	// Block the calling thread until the GPU signals this fence
	virtual void Wait() pure;
	// Release the fence resource
	virtual void Destroy() pure;

protected:
	// Only the GPU context can create fences
	FGpuFence() = default;
};
