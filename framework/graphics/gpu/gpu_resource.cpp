// ----------------------------------------------------------------
// File: gpu_resource.cpp
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#include "gpu_resource.h"
#include "gpu_context.h"

// ----------------------------------------------------------------
// Function:	Destroy
// Description:	N/A
// ----------------------------------------------------------------
void FGpuResource::Destroy(FGpuResource* p) noexcept
{
	p->~FGpuResource();
	::operator delete(p);
}

// ----------------------------------------------------------------
// Function:	Release
// Description:	N/A
// ----------------------------------------------------------------
void FGpuNativeResource::Release()
{
	FGpuResource::Destroy(this);
}

// ----------------------------------------------------------------
// Function:	Release
// Description:	N/A
// ----------------------------------------------------------------
void FGpuProxyResource::Release()
{
	m_pContext->Delete(this);
}

// ----------------------------------------------------------------
// Function:	 ReleaseApiResource
// Description:	N/A
// ----------------------------------------------------------------
void FGpuProxyResource::ReleaseApiResource()
{
	FGpuNativeResource* pResource = m_pNativeResource;
	if (pResource)
	{
		m_pNativeResource = nullptr;
		pResource->Release();
	}
}
