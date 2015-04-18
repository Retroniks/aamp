// ----------------------------------------------------------------
// File: gpu_resource.h
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#pragma once

#include "gpu_types.h"

// ----------------------------------------------------------------
// Class:		FGPUResource
// Description: N/A
// ----------------------------------------------------------------
class FGPUResource
{
	F_DISALLOW_COPY_AND_ASSIGN(FGPUResource);

public:
	FGPUResource() { }
	virtual ~FGPUResource() { }
	virtual void OnDestroy() { }
};
