// ----------------------------------------------------------------
// File: gpu_resource.h
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#pragma once

#include <framework/base/base.h>

class FGpuContext;

// When the GPU object behind a resource is created
enum class FGpuResourceCreateMode : uint8
{
	IMMEDIATE,	// Created before CreateTexture/CreateBuffer returns
	QUEUED,		// Created later on the GPU thread within a per-frame budget
};

// ----------------------------------------------------------------
// Class:		FGpuResource
// Description:	Abstract base for all GPU-managed resources
// ----------------------------------------------------------------
class FGpuResource
{
public:
	// Release resource
	virtual void Release() pure;

	// Intercepts all delete and routes to Release() before the destructor runs
	inline void operator delete(FGpuResource* p, std::destroying_delete_t) noexcept { p->Release(); }
	// Destroys a resource and deallocates memory
	static void Destroy(FGpuResource* p) noexcept;

protected:
	FGpuResource() = default;
	virtual ~FGpuResource() = default;
};

// ----------------------------------------------------------------
// Class:		FGpuNativeResource
// Description:	Base class for GPU API objects (textures, buffers, etc)
// ----------------------------------------------------------------
class FGpuNativeResource : public FGpuResource
{
public:
	// Release resource
	virtual void Release() override;

protected:
	FGpuNativeResource() = default;
	virtual ~FGpuNativeResource() = default;
};

// ----------------------------------------------------------------
// Class:		FGpuProxyResource
// Description:	Base for user-facing GPU resource wrappers
// ----------------------------------------------------------------
class FGpuProxyResource : public FGpuResource
{
public:
	// Release resource
	virtual void Release() override;

	// Sets the underlying resource
	void SetNativeResource(FGpuNativeResource* pResource) { m_pNativeResource = pResource; }
	// Returns the lazily-initialized underlying resource or nullptr before first use
	FGpuNativeResource* GetNativeResource() const { return m_pNativeResource; }

protected:
	FGpuProxyResource() = default;
	virtual ~FGpuProxyResource() = default;

	// Release and clear the underlying resource
	void ReleaseApiResource();

protected:
	// Owning GPU context
	FGpuContext* m_pContext = nullptr;
	// Underlying API resource
	FGpuNativeResource* m_pNativeResource = nullptr;
};
