// ----------------------------------------------------------------
// File: gpu_context.h
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#pragma once

#include <framework/base/math/vec2.h>
#include <framework/base/math/mat4.h>
#include <framework/base/types/uniqueptr.h>
#include <framework/base/container/string.h>
#include <framework/driver/devicedriver.h>
#include "gpu_types.h"
#include "gpu_resource.h"
#include "gpu_buffer.h"
#include "gpu_transfer.h"

class FReader;
class FWriter;
class FWindow;
class FGpuContext;
class FGpuBuffer;
class FGpuCommand;
class FGpuFence;
class FGpuSampler;
class FGpuShaderBinary;
class FGpuTransferBuffer;
class FGpuTexture;
class FGpuPipelineRecord;
class FGpuResourceManager;
struct FGpuTextureDesc;
struct FGpuSamplerDesc;

// ----------------------------------------------------------------
// Struct:		FGpuContextDesc
// Description:	N/A
// ----------------------------------------------------------------
struct FGpuContextDesc
{
	// Name GPU context class
	FString m_ClassName;
	// Name of application
	FString m_ApplicationName;
	// Shared resources with context
	FGpuContext* m_pShareContext = nullptr;
	// Default swap interval
	FGpuSwapInterval m_SwapInterval = FGpuSwapInterval::VSYNC;
	// Validation level, 0 = off, 1 = validation, 2 = extended validation
	int m_ValidationLevel = 0;
	// Draws and compute dispatches expected per frame, backends that preallocate per frame resources size them from it
	int m_nExpectedDrawsPerFrame = 1024;
	// Prefer a discrete GPU when selecting the rendering device, if available
	bool m_bFavorDiscreteGPU = true;
};

// ----------------------------------------------------------------
// Struct:		FGpuInfo
// Description:	N/A
// ----------------------------------------------------------------
struct FGpuInfo
{
	FString m_DisplayName;														// Name and version for logs
	FString m_ShortName;														// Stable name without spaces
	FString m_DeviceName;														// Name of the graphics device
	FGpuVendor m_Vendor = F_GPU_VENDOR_UNKNOWN;									// GPU vendor
};

// ----------------------------------------------------------------
// Struct:		FGpuCapabilities
// Description:	N/A
// ----------------------------------------------------------------
struct FGpuCapabilities
{
	int m_AlignmentIndexBuffer = 0;												// All index buffers must be aligned to this value
	int m_AlignmentVertexBuffer = 0;											// All vertex buffers must be aligned to this value
	int m_AlignmentStorageBuffer = 0;											// All storage buffers must be aligned to this value
	int m_AlignmentConstantBuffer = 0;											// All constant buffers must be aligned to this value

	bool m_bSupportsStorageBuffer = false;										// Supports shader storage buffers
	bool m_bSupportsComputeShader = false;										// Supports compute shaders
	bool m_bSupportsHardwarePCF = false;										// Supports hardware shadow map PCF
	bool m_bSwapchainSRGB = false;												// Swapchain encodes linear fragment output as sRGB
	bool m_bFramebufferOriginBottomLeft = false;								// Rendered texture rows start at the bottom of the image, as F_FRAMEBUFFER_UV flips
};

// ----------------------------------------------------------------
// Struct:		FGpuTransforms
// Description:	Mapping from universal coordinate spaces to native
// ----------------------------------------------------------------
struct FGpuTransforms
{
	mat4 m_NativeClipSpaceTransform = mat4::ConstructIdentity();				// Transforms universal clip space to native
	mat4 m_ShadowBiasTransform = mat4::ConstructIdentity();						// Maps clip-space NDC to shadow map UV/Z
};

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
	// Flags (FGpuCommandBufferFlags)
	int m_Flags;
};

// ----------------------------------------------------------------
// Class:		FGpuContextStats
// Description:	Counters of the last dispatched command buffer and the peaks since creation
// ----------------------------------------------------------------
class FGpuContextStats
{
public:
	// Count a draw call in the command buffer being dispatched
	void AddGeometryCommand() { m_nDispatchGeometryCommands++; }
	// Count a compute dispatch in the command buffer being dispatched
	void AddComputeDispatch() { m_nDispatchComputeDispatches++; }
	// Publish the counters of the dispatched command buffer and update the peaks, constant bytes are 0 without a frame local constant buffer
	void EndDispatch(size_t nConstantBytes = 0, size_t nConstantCapacity = 0);

	// Number of draw calls
	int32 GetGeometryCommands() const { return m_nGeometryCommands; }
	// Number of compute dispatches
	int32 GetComputeDispatches() const { return m_nComputeDispatches; }
	// Most draw calls and compute dispatches in one command buffer, compare with FGpuContextDesc::m_nExpectedDrawsPerFrame
	int32 GetPeakDrawsPerFrame() const { return m_nPeakDrawsPerFrame; }
	// Most bytes of the frame local constant buffer used by one command buffer
	size_t GetPeakConstantBytes() const { return m_nPeakConstantBytes; }
	// Size of the frame local constant buffer in bytes, 0 if the driver has none
	size_t GetConstantCapacity() const { return m_nConstantCapacity; }

private:
	int32 m_nGeometryCommands = 0;
	int32 m_nComputeDispatches = 0;
	int32 m_nPeakDrawsPerFrame = 0;
	int32 m_nDispatchGeometryCommands = 0;
	int32 m_nDispatchComputeDispatches = 0;
	size_t m_nPeakConstantBytes = 0;
	size_t m_nConstantCapacity = 0;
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
	virtual bool Create(FWindow*, const FGpuContextDesc&) pure;
	// Destroy context
	virtual void Destroy() pure;
	// Makes the context active for the the calling thread
	virtual void Activate() pure;
	// Clears the active context for the the calling thread
	virtual void Deactivate() pure;

	// Stage a compiled shader binary for the next commit (thread-safe)
	virtual void StageShaderBinary(FGpuShaderBinary&& Binary) pure;
	// Commit all staged shader binaries to the driver, must be called on the context thread
	virtual void CommitShaderBinaries() pure;

	// Start recording the pipelines used from here on
	virtual void StartPipelineRecord() pure;
	// Stop recording and return the pipelines used, the record is empty when there was nothing to record
	virtual FGpuPipelineRecord StopPipelineRecord() pure;
	// Build the pipelines a record holds, importing the optional local pipeline cache first, needs the context thread
	virtual void ReplayPipelines(const FGpuPipelineRecord&) pure;

	// Dispatch command buffer
	virtual void Dispatch(FGpuCommandBufferDesc&) pure;
	// Dispatch command buffer and return a fence that signals when complete
	virtual FGpuFence* DispatchAndFence(FGpuCommandBufferDesc&) pure;
	// Wait for all pending GPU work to complete
	virtual void WaitForGpuIdle() pure;

	// Allocates and creates a new buffer resource (thread-safe)
	virtual FGpuBuffer* CreateBuffer(const FGpuBufferDesc&) pure;
	// Allocates and creates a new transfer buffer resource (thread-safe)
	virtual FGpuTransferBuffer* CreateTransferBuffer(const FGpuTransferBufferDesc&) pure;
	// Creates a texture resource from a descriptor (thread-safe)
	virtual FGpuTexture* CreateTexture(const FGpuTextureDesc&) pure;
	// Creates a sampler object from a descriptor (thread-safe)
	virtual FGpuSampler* CreateSampler(const FGpuSamplerDesc&) pure;

	// Delete a resource after it is no longer in use
	virtual void Delete(FGpuResource*) pure;

	// Returns context information
	virtual const FGpuInfo& GetInfo() const pure;
	// Returns context capabilites
	virtual const FGpuCapabilities& GetCapabilities() const pure;
	// Returns transforms from universal coordinate spaces to native
	virtual const FGpuTransforms& GetTransforms() const pure;
	// Returns statistics
	virtual const FGpuContextStats& GetStatistics() const pure;
	// Returns the monotonic submission counter (incremented once per Dispatch)
	virtual uint64 GetLastSubmittedId() const pure;
	// Returns the ID of the last submission confirmed complete by the GPU
	virtual uint64 GetLastCompletedId() const pure;

	// Returns a cached builtin sampler, creating it on first use
	FGpuSampler* GetBuiltinSampler(FGpuBuiltinSampler Sampler);
	// Returns the transfer manager for this context
	FGpuTransferManager* GetTransferManager() { return m_TransferManager; }
	// Returns the manager for queued GPU resources while the context is created
	FGpuResourceManager* GetResourceManager() { return m_ResourceManager; }

protected:
	// Destroy the cached builtin samplers while the driver context is still valid
	void DestroyBuiltinSamplers();

	// Sort commands by priority, shader and render state within each range delimited by a barrier, only when the sort flag is set
	static void SortCommandBuffer(FGpuCommandBufferDesc&);
	// Dump the command buffer and break when a command is reached without a matching begin-render
	static void LogBeginEndRenderMismatch(const FGpuCommand* const* ppCommands, int nCommands, int iCommand);

protected:
	FUniquePtr<FGpuTransferManager> m_TransferManager;
	FUniquePtr<FGpuResourceManager> m_ResourceManager;
	FUniquePtr<FGpuSampler> m_aBuiltinSamplers[F_GPU_SAMPLER_COUNT];
};
