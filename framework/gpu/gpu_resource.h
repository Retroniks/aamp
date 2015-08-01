// ----------------------------------------------------------------
// File: gpu_resource.h
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#pragma once

#include <framework/base/class.h>
#include <framework/base/concurrency/mutex.h>

class FGpuContext;

// ----------------------------------------------------------------
// Class:		FGpuApiResource
// Description: N/A
// ----------------------------------------------------------------
class FGpuApiResource
{
public:
	FGpuApiResource(FGpuContext* pContext) : m_pContext(pContext) { }
	virtual ~FGpuApiResource() { }

	// Returns the context from where this resource was created
	FGpuContext* GetContext() { return m_pContext; }

protected:
	FAtomicPointer<FGpuContext> m_pContext;
};

// ----------------------------------------------------------------
// Class:		FGpuResource
// Description: N/A
// ----------------------------------------------------------------
class FGpuResource : public FClass
{
public:
	// Set the underlying API implementation
	void SetApiResource(FGpuApiResource* pApiResource) { m_pApiResource = pApiResource; }
	// Returns the underlying API implementation
	FGpuApiResource* GetApiResource() { return m_pApiResource; }
	// Delete this
	void Delete();
	// Overload delete operator to catch invalid usage
	void operator delete (void*) { F_BREAKPOINT; /* Call Delete to delete a GPU resource */ }

protected:
	FAtomicPointer<FGpuApiResource> m_pApiResource;
};

// ----------------------------------------------------------------
// Class:		FGpuResourceDeleter
// Description: N/A
// ----------------------------------------------------------------
struct FGpuResourceDeleter
{
	static void Delete(const FClass* pClass)
	{
		FGpuResource* pResource = FSafeCast<FGpuResource>(const_cast<FClass*>(pClass));
		F_ASSERT(pResource != nullptr);
		pResource->Delete();
	}
};

// ----------------------------------------------------------------
// Class:		FGpuResourceDeferredDelete
// Description: N/A
// ----------------------------------------------------------------
class FGpuResourceDeferredDelete
{
	struct LDeferredDelete
	{
		FGpuResource* m_pResource;
		int m_nKeepAliveFrames;
	};

public:
	~FGpuResourceDeferredDelete();

	// Adds a resource for deferred deletion
	void Add(FGpuResource*);
	// Do the actual deferred deletion of resources for the active context. If bOnContextDestroy is set all resources for that context will be deleted regardless
	void Update(FGpuContext*, bool bOnContextDestroy);

	// Returns the global instance
	static FGpuResourceDeferredDelete& GetInstance();

private:
	FArrayPOD<LDeferredDelete> m_DeferredDelete;
	FMutex m_Mutex;
};
