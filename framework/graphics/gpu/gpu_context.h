// ----------------------------------------------------------------
// File: gpu_context.h
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#pragma once

#include <framework/base/math/vec2.h>
#include <framework/base/types/uniqueptr.h>
#include <framework/base/container/array.h>
#include <framework/app/window.h>
#include <framework/driver/devicedriver.h>
#include "gpu_types.h"
#include "gpu_resource.h"
#include "gpu_buffer.h"
#include "gpu_transfer.h"
#include "gpu_pipeline.h"

class FGpuBuffer;
class FGpuCommand;
class FGpuFence;
class FGpuSampler;
class FGpuShaderBinary;
class FGpuTransferBuffer;
class FGpuTexture;
struct FGpuTextureDesc;
struct FGpuSamplerDesc;

// ----------------------------------------------------------------
// Class:		FGpuCommandBufferDesc
// Description:	N/A
// ----------------------------------------------------------------
class FGpuCommandBufferDesc
{
public:
	// Construct an empty command buffer
	FGpuCommandBufferDesc() : m_ppCommands(nullptr), m_nCommands(0), m_Flags(0) { }
	// Construct a command buffer with the specified command list and flags
	FGpuCommandBufferDesc(const FGpuCommand** ppCommands, int nCommands, int Flags) : m_ppCommands(ppCommands), m_nCommands(nCommands), m_Flags(Flags) { }

	// Pointer to command buffer
	FGpuCommand const** m_ppCommands;
	// Number of commands
	int m_nCommands;
	// Flags (LGpuCommandBufferFlags)
	int m_Flags;
};

// ----------------------------------------------------------------
// Class:		FGpuContextStats
// Description:	N/A
// ----------------------------------------------------------------
class FGpuContextStats
{
public:
	void Reset()
	{
		m_nGeometryCommands = 0;
		m_nTriangles = 0;
	}

	// Number of draw calls
	int32 m_nGeometryCommands;
	// Number of triangles
	int32 m_nTriangles;
};

// ----------------------------------------------------------------
// Class:		FGpuContext
// Description:	GPU device abstraction layer
// ----------------------------------------------------------------
class FGpuContext : public FDeviceDriver
{
	F_CLASS_DECLARE(FGpuContext, FDeviceDriver);

public:
	FGpuContext() = default;
	~FGpuContext();

	// Create context and optionally share resources with the active context
	virtual bool Create(FWindow*, const FWindowGpuContextInfo&) pure;
	// Destroy context
	virtual void Destroy() pure;
	// Makes the context active for the the calling thread
	virtual void Activate() pure;
	// Clears the active context for the the calling thread
	virtual void Deactivate() pure;

	// Load shaders
	virtual bool LoadShaders(const FArray<FGpuShaderBinary>&) pure;

	// Start recording used pipelines
	virtual void StartPipelineRecord() pure;
	// Stop recording and return the list of recorded pipeline descriptors
	virtual FArray<FGpuPipelineDesc> StopPipelineRecord() pure;
	// Precompile a list of pipelines
	virtual void BuildPipelines(const FArray<FGpuPipelineDesc>&) pure;

	// Dispatch command buffer
	virtual void Dispatch(FGpuCommandBufferDesc&) pure;
	// Dispatch command buffer and return a fence that signals when complete
	virtual FGpuFence* DispatchAndFence(FGpuCommandBufferDesc&) pure;
	// Wait for all pending GPU work to complete
	virtual void WaitForGPUIdle() pure;

	// Allocates and creates a new buffer resource
	virtual FGpuBuffer* CreateBuffer(const FGpuBufferDesc&) pure;
	// Allocates and creates a new transfer buffer resource
	virtual FGpuTransferBuffer* CreateTransferBuffer(const FGpuTransferBufferDesc&) pure;
	// Creates a texture resource from a descriptor
	virtual FGpuTexture* CreateTexture(const FGpuTextureDesc&) pure;
	// Creates a sampler object from a descriptor
	virtual FGpuSampler* CreateSampler(const FGpuSamplerDesc&) pure;

	// Delete a resource after it is no longer in use
	virtual void Delete(FGpuResource*) pure;

	// Set the swap interval at runtime
	virtual void SetSwapInterval(FGpuSwapInterval Interval) { m_SwapInterval = Interval; }

	// Returns the dimensions of the backbuffer
	virtual ivec2 GetBackbufferSize() const pure;
	// Returns the backend vendor
	virtual FGpuVendor GetVendor() const pure;
	// Returns capabilites
	virtual const FGpuCapabilities& GetCapabilities() const pure;
	// Returns statistics
	virtual const FGpuContextStats& GetStatistics() const pure;
	// Returns the monotonic submission counter (incremented once per Dispatch)
	virtual uint64 GetLastSubmittedID() const pure;
	// Returns the ID of the last submission confirmed complete by the GPU
	virtual uint64 GetLastCompletedID() const pure;

	// Called when the window that owns this context is resized
	virtual void OnWindowResize(FWindow*) pure;

	// Returns a cached builtin sampler, creating it on first use
	FGpuSampler* GetBuiltinSampler(FGpuBuiltinSampler Sampler);
	// Returns the transfer manager for this context
	FGpuTransferManager* GetTransferManager() { return m_pTransferManager; }
	// Returns the current swap interval
	FGpuSwapInterval GetSwapInterval() const { return m_SwapInterval; }

protected:
	void DestroyBuiltinSamplers();
	static void SortCommandBuffer(FGpuCommandBufferDesc&);

protected:
	FGpuSwapInterval m_SwapInterval = FGpuSwapInterval::VSYNC;
	FGpuTransferManager* m_pTransferManager = nullptr;
	FUniquePtr<FGpuSampler> m_aBuiltinSamplers[F_GPU_SAMPLER_COUNT];
};
