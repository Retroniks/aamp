// ----------------------------------------------------------------
// File: gpu_resource.h
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#pragma once

#include "gpu_types.h"

class FGpuContext;

// ----------------------------------------------------------------
// Class:		FGpuResource
// Description: N/A
// ----------------------------------------------------------------
class FGpuResource
{
	F_DISALLOW_COPY_AND_ASSIGN(FGpuResource);

public:
	FGpuResource(FGpuContext* pContext) : m_pContext(pContext) { }
	virtual ~FGpuResource() { }
	virtual void OnDestroy() { }

protected:
	FGpuContext* m_pContext;
};
