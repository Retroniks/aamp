// ----------------------------------------------------------------
// File: gpu_resource.h
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#pragma once

#include "gpu_types.h"

// ----------------------------------------------------------------
// Class:		FRenderBackendResource
// Description: N/A
// ----------------------------------------------------------------
class FRenderBackendResource
{
	F_DISALLOW_COPY_AND_ASSIGN(FRenderBackendResource);

public:
	FRenderBackendResource() { }
	virtual ~FRenderBackendResource() { }
	virtual void OnDestroy() { }
};
