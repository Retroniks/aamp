// ----------------------------------------------------------------
// File: rendercontext.h
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#pragma once

#include <framework/base/types/uniqueptr.h>
#include <framework/base/types/color.h>
#include <framework/base/container/array.h>
#include <framework/base/container/staticstring.h>
#include <framework/base/concurrency/mutex.h>
#include <framework/base/math/mat4.h>
#include <framework/base/math/viewfrustum.h>
#include <framework/base/memory/allocator_linear.h>
#include <framework/graphics/gpu/gpu_types.h>
#include "bufferallocator.h"
#include "viewport.h"

class FGpuGraphicsAttrib;
class FGpuComputeAttrib;
class FGpuBuffer;
class FGpuThread;
class FGpuContext;
class FGpuCommand;
class FGpuCommand_Chain;
class FGpuGeometry;
class FGpuFramebuffer;

inline constexpr int F_RENDERCONTEXT_MAX_PASSES		= 16;
inline constexpr int F_RENDERCONTEXT_MAX_MATRICES	= 16;
inline constexpr int F_RENDERCONTEXT_MAX_VIEWPORTS	= 16;

// Clone flags
enum
{
	F_RENDERCONTEXT_CLONE_ATTRIB	= F_BIT(0),		// Clone attrib into frame memory
	F_RENDERCONTEXT_CLONE_GEOMETRY	= F_BIT(1),		// Clone geometry into frame memory
};

// ----------------------------------------------------------------
// Class:		FRenderPassContext
// Description:	N/A
// ----------------------------------------------------------------
class FRenderPassContext
{
	F_DELETE_COPY_MOVE_ASSIGN(FRenderPassContext);

public:
	FRenderPassContext() = default;
	~FRenderPassContext() = default;

	// Returns true if the pass is empty
	bool IsEmpty() const { return m_nCommands.load(std::memory_order_relaxed) == 0; }
	// Returns true if the pass has at least one non-barrier (non-Begin/End) command
	bool HasContent() const { return m_nNonBarrierCommands.load(std::memory_order_relaxed) > 0; }
	// Returns true if the pass is created
	bool IsCreated() const { return m_nMaxCommands > 0; }
	// Returns true if the pass is submitted for rendering and can not be used
	bool IsSubmitted() const { return m_bSubmitted; }

	// Clear pass
	void Clear();
	// Declare pass
	void Declare(const char* pName, int nMaxCommands, bool bSort);
	// Add command
	void Add(FMemoryAllocatorLinear* pAllocator, const FGpuCommand* pCommand);
	// Submit to thread for rendering
	void Submit(FRenderContext*, FGpuThread*, FGpuContext*);

private:
	FStaticString m_Name;
	FMutex m_AllocMutex;
	std::atomic<const FGpuCommand**> m_ppCommands = nullptr;
	std::atomic<uint32> m_nCommands = 0;
	std::atomic<uint32> m_nNonBarrierCommands = 0;
	uint32 m_nMaxCommands = 0;
	bool m_bSubmitted = false;
	bool m_bSort = false;
};

// ----------------------------------------------------------------
// Class:		FRenderContextSharedData
// Description:	N/A
// ----------------------------------------------------------------
struct FRenderContextSharedData
{
	FRenderContextSharedData() { }

	FRenderPassContext m_aPasses[F_RENDERCONTEXT_MAX_PASSES];
	FMemoryAllocatorLinear m_Allocator;
	FUniquePtr<FGpuBufferAllocator> m_BufferAllocator;
	void* m_pUserData;
};

// ----------------------------------------------------------------
// Class:		FRenderContext
// Description:	N/A
// ----------------------------------------------------------------
class FRenderContext
{
	// State saved when BeginRender suspends an outer block for a nested inner block
	struct FBeginRenderState
	{
		const FGpuFramebuffer* m_pFramebuffer;
		int m_MipLevel;
	};

public:
	FRenderContext();
	FRenderContext(const FRenderContext&);
	virtual ~FRenderContext();

	// Create render context with per frame system memory and dynamic vertex and index buffers, sizes are in bytes
	void Create(FGpuContext* pGpuContext, size_t nSystemMemoryBytes, size_t nVertexBufferBytes, size_t nIndexBufferBytes, void* pUserData);
	// Declare a pass
	void DeclarePass(int iPass, const char* pName, int nMaxCommands, bool bSort);

	// Begin a new frame
	void Clear();
	// Submit pass to GPU context on calling thread
	void SubmitPass(int iPass);
	// Submit pass to GPU thread
	void SubmitPass(int iPass, FGpuThread&);
	// Returns true if the specified pass is empty (has no commands at all, including Begin/End)
	bool IsEmptyPass(int iPass) const;
	// Returns true if the specified pass has at least one non-barrier command
	bool IsValidPass(int iPass) const;

	// Adds a command
	void Add(int iPass, FGpuCommand*);
	// Begin render to framebuffer
	void BeginRender(int iPass, const FGpuFramebuffer*, int iMipLevel, int ClearFlags = 0, const FColor128Linear& ClearColor = FColor128Linear{}, float32 ClearDepth = 1.0f, uint8 ClearStencil = 0);
	// Begin render to the swapchain
	void BeginRenderSwapchain(int iPass, const FGpuSwapchainDesc* pDesc, int ClearFlags = 0, const FColor128Linear& ClearColor = FColor128Linear{}, float32 ClearDepth = 1.0f, uint8 ClearStencil = 0);
	// Helper: Adds a end render command
	void EndRender(int iPass);
	// Helper: Adds an end frame command
	void EndFrame(int iPass);
	// Route all subsequent Add calls for iPass into a new chain
	void BeginChain(int iPass, uint16 nMaxCommands);
	// Finalize the active chain for iPass
	void EndChain(int iPass);
	// Helper: Adds a geometry command
	void RenderGeometry(int iPass, int Priority, const FGpuGraphicsAttrib* pAttrib, const FGpuGeometry* pGeometry, int CloneFlags = 0, uint32 BarrierFlags = F_GPU_BARRIER_NONE);
	// Helper: Adds an instanced geometry command
	void RenderGeometryInstanced(int iPass, int Priority, const FGpuGraphicsAttrib* pAttrib, const FGpuGeometry* pGeometry, uint32 nInstances, uint32 iFirstInstance, int CloneFlags = 0, uint32 BarrierFlags = F_GPU_BARRIER_NONE);
	// Helper: Adds an indirect geometry command
	void RenderGeometryIndirect(int iPass, int Priority, const FGpuGraphicsAttrib* pAttrib, const FGpuGeometry* pGeometry, FGpuBuffer* pIndirectBuffer, uint32 nDrawCount, uint32 IndirectOffset, uint32 BarrierFlags = F_GPU_BARRIER_NONE);
	// Helper: Adds a compute dispatch command
	void DispatchCompute(int iPass, const FGpuComputeAttrib* pAttrib, uint32 GroupCountX, uint32 GroupCountY, uint32 GroupCountZ, uint32 BarrierFlags = F_GPU_BARRIER_NONE);
	// Helper: Adds an indirect compute dispatch command
	void DispatchComputeIndirect(int iPass, const FGpuComputeAttrib* pAttrib, FGpuBuffer* pIndirectBuffer, uint32 IndirectOffset = 0, uint32 BarrierFlags = F_GPU_BARRIER_NONE);

	// Push viewport to stack
	void PushViewport(const FViewport&);
	// Push viewport to stack
	void PushViewport(const FViewport*);
	// Pop viewport from stack
	void PopViewport();
	// Returns the top viewport
	const FViewport* GetViewport();

	// Push view transform
	void PushViewTransform(const mat4& ViewTransform);
	// Pop view transform
	void PopViewTransform();
	// Returns the view position
	vec3 GetViewPosition();
	// Returns the projection transform
	mat4 GetProjectionTransform();
	// Returns the view transform
	const mat4& GetViewTransform();
	// Returns the view transform inverse
	const mat4& GetViewTransformInverse();
	// Returns the view projection transform
	const mat4& GetViewProjectionTransform();
	// Returns the view frustum
	const FViewFrustum& GetViewFrustum();

	// Allocates frame scoped memory
	void* Alloc(size_t nBytes, const void* pInitialData = nullptr);
	// Helper: Allocates any type and call it's constructor
	template <typename T> T* Alloc();
	// Helper: Allocates any type and forwards args to its constructor
	template <typename T, typename... TArgs> T* Alloc(TArgs&&... Args);
	// Helper: Allocates any type and call it's constructor
	template <typename T> T* Alloc(int nCount, bool bInitialize);
	// Helper: Allocates an attrib
	FGpuGraphicsAttrib* AllocGraphicsAttrib(const FGpuGraphicsAttrib* pTemplate = nullptr);
	// Helper: Allocates compute attributes
	FGpuComputeAttrib* AllocComputeAttrib(const FGpuComputeAttrib* pTemplate = nullptr);
	// Helper: Allocates a dynamic buffer
	FGpuBuffer* AllocBuffer(uint32 Usage, size_t nBytes, const void* pData);
	// Helper: Allocates a geometry
	FGpuGeometry* AllocGeometry();
	// Helper: Allocates a command chain
	FGpuCommand_Chain* AllocChain(uint16 nMaxCommands);

	// Returns the next sequential priority
	int GetNextSequentialPriority(int nIncrements);

	// Returns the last heap usage in bytes
	size_t GetHeapLastUsage() const { return m_pSharedData->m_Allocator.GetBytesAllocated(); }
	// Returns the heap capacity in bytes
	size_t GetHeapCapacity() const { return m_pSharedData->m_Allocator.GetSize(); }
	// Returns the last vertex buffer usage in bytes
	size_t GetVertexBufferLastUsage() const { return m_pSharedData->m_BufferAllocator->GetVertexAllocator().GetBytesAllocated(); }
	// Returns the vertex buffer capacity in bytes
	size_t GetVertexBufferCapacity() const { return m_pSharedData->m_BufferAllocator->GetVertexAllocator().GetSize(); }
	// Returns the last index buffer usage in bytes
	size_t GetIndexBufferLastUsage() const { return m_pSharedData->m_BufferAllocator->GetIndexAllocator().GetBytesAllocated(); }
	// Returns the index buffer capacity in bytes
	size_t GetIndexBufferCapacity() const { return m_pSharedData->m_BufferAllocator->GetIndexAllocator().GetSize(); }
	// Returns userdata pointer
	void* GetUserData() { return m_pSharedData->m_pUserData; }
	// Returns userdata pointer
	const void* GetUserData() const { return m_pSharedData->m_pUserData; }
	// Returns the GPU context the render context was created with
	FGpuContext* GetGpuContext() const { return m_pGpuContext; }

private:
	// Push a render block and add its begin command, suspending the active outer block
	void AddBeginRender(int iPass, const FGpuFramebuffer*, int iMipLevel, const FGpuSwapchainDesc*, int ClearFlags, const FColor128Linear& ClearColor, float32 ClearDepth, uint8 ClearStencil);

private:
	// Must be 16-byte aligned
	FArrayInplace<mat4, F_RENDERCONTEXT_MAX_MATRICES> m_ViewTransformStack;
	FArrayInplace<FViewport, F_RENDERCONTEXT_MAX_VIEWPORTS> m_ViewportStack;
	FArrayInplace<FBeginRenderState, 4> m_BeginStack[F_RENDERCONTEXT_MAX_PASSES];

	FGpuContext* m_pGpuContext = nullptr;
	FGpuCommand_Chain* m_pCaptureChain[F_RENDERCONTEXT_MAX_PASSES] = {};
	FRenderContextSharedData* m_pSharedData = nullptr;

	FViewFrustum m_ViewFrustum;
	mat4 m_ViewTransformInverse;
	mat4 m_ViewProjectionTransform;
	mat4 m_NativeClipSpaceTransform;

	std::atomic<int> m_IncrementalPriority = 0;

	bool m_ViewTransformInverse_bDirty = false;
	bool m_ViewProjectionTransform_bDirty = false;
	bool m_ViewFrustum_bDirty = false;
	bool m_bFork = false;
};

// ----------------------------------------------------------------
// Function:	Alloc
// Description:	N/A
// ----------------------------------------------------------------
template <typename T>
F_INLINE T* FRenderContext::Alloc()
{
	T* pData = (T*)Alloc(sizeof(T));
	return FPlacementNew<T>(pData);
}

// ----------------------------------------------------------------
// Function:	Alloc
// Description:	Allocates T and forwards args to its constructor.
// ----------------------------------------------------------------
template <typename T, typename... TArgs>
F_INLINE T* FRenderContext::Alloc(TArgs&&... Args)
{
	T* pData = (T*)Alloc(sizeof(T));
	return FPlacementNew<T>(pData, static_cast<TArgs&&>(Args)...);
}

// ----------------------------------------------------------------
// Function:	Alloc
// Description:	N/A
// ----------------------------------------------------------------
template <typename T>
F_INLINE T* FRenderContext::Alloc(int nCount, bool bInitialize)
{
	T* pData = (T*)Alloc(nCount * sizeof(T));

	if (bInitialize)
	{
		for (int i = 0; i < nCount; i++)
			FPlacementNew<T>(pData + i);
	}

	return pData;
}
