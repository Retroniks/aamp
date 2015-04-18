// ----------------------------------------------------------------
// File: gpu_resource.h
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#pragma once

#include "gpu_types.h"

// ----------------------------------------------------------------
// Class:		FGpuResource
// Description: N/A
// ----------------------------------------------------------------
class FGpuResource
{
	F_DISALLOW_COPY_AND_ASSIGN(FGpuResource);

public:
	FGpuResource() { }
	virtual ~FGpuResource() { }
	virtual void OnDestroy() { }
};
