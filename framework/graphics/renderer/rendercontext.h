// ----------------------------------------------------------------
// File: rendercontext.h
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#pragma once

#include <framework/base/types/uniqueptr.h>
#include <framework/base/container/array.h>
#include <framework/base/container/bitarray.h>
#include <framework/base/container/staticstring.h>
#include <framework/base/concurrency/mutex.h>
#include <framework/base/math/mat4.h>
#include <framework/base/math/viewfrustum.h>
#include <framework/base/memory/allocator_linear.h>
//#include <framework/graphics/gpu/gpu_buffer.h>
#include "viewport.h"

class FColor128f;
class FGpuAttrib;
class FGpuThread;
class FGpuContext;
class FGpuCommand;
class FGpuCommand_Chain;
class FGpuGeometry;
class FGpuFramebuffer;

inline constexpr int F_RENDERCONTEXT_MAX_PASSES		= 16;
inline constexpr int F_RENDERCONTEXT_MAX_MATRICES	= 16;
inline constexpr int F_RENDERCONTEXT_MAX_VIEWPORTS	= 16;

// ----------------------------------------------------------------
// Class:		FGpuBufferAllocator
// Description:	Incremental GPU memory allocator
// ----------------------------------------------------------------
class FGpuBufferAllocator
{
	F_DELETE_COPY_MOVE_ASSIGN(FGpuBufferAllocator);

public:
	FGpuBufferAllocator(FGpuContext*, int VBSize, int IBSize);
	~FGpuBufferAllocator();

	// Clear memory
	void Clear();
	// Allocates a dynamic buffer view and copies data into CPU staging. Only valid for one frame
	FGpuBuffer* Alloc(class FRenderContext* pRC, uint32 Usage, int ByteWidth, const void* pData);
	// Flush CPU staging data to GPU via UploadBufferData
	void FlushUploads(FGpuContext*);

private:
	FGpuBuffer* m_pVB = nullptr;
	FGpuBuffer* m_pIB = nullptr;

	uint8* m_pVBStaging = nullptr;
	uint8* m_pIBStaging = nullptr;

	FMemoryAllocatorLinear m_VBAllocator;
	FMemoryAllocatorLinear m_IBAllocator;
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
public:
	FRenderContext();
	FRenderContext(const FRenderContext&);
	virtual ~FRenderContext();

	// Create render context
	void Create(FGpuContext* pGpuContext, int SysMem, int VertexBufferMem, int IndexBufferMem, void* pUserData);
	// Declare a pass
	void DeclarePass(int iPass, const char* pName, int nMaxCommands, bool bSort);

	// Begin a new frame
	void Clear();
	// Submit pass to GPU context on calling thread
	void SubmitPass(int iPass);
	// Submit pass to GPU thread
	void SubmitPass(int iPass, FGpuThread&);
	// Returns true if the specified pass is empty
	bool IsEmptyPass(int iPass) const;

	// Adds a command
	void Add(int iPass, FGpuCommand*);
	// Begin render to framebuffer
	void BeginRender(int iPass, const FGpuFramebuffer*, int iMipLevel, int ClearFlags = 0, const FColor128f& ClearColor = FColor128f{}, fp32 ClearDepth = 1.0f, uint8 ClearStencil = 0);
	// Helper: Adds a geometry command
	void RenderGeometry(int iPass, int Priority, FGpuAttrib* pAttrib, const FGpuGeometry* pGeometry, uint32 nInstances = 1, uint32 iFirstInstance = 0);
	// Helper: Adds an indirect geometry command
	void RenderGeometryIndirect(int iPass, int Priority, FGpuAttrib* pAttrib, const FGpuGeometry* pGeometry, FGpuBuffer* pIndirectBuffer, uint32 nDrawCount, uint32 IndirectOffset = 0);
	// Helper: Adds a compute dispatch command
	void DispatchCompute(int iPass, FGpuAttrib* pAttrib, FGpuBuffer* const* ppStorageBuffers, int nStorageBuffers, uint32 GroupCountX, uint32 GroupCountY = 1, uint32 GroupCountZ = 1);
	// Helper: Adds a end render command
	void EndRender(int iPass);

	// Push viewport to stack
	void PushViewport(const FViewport&);
	// Push viewport to stack
	void PushViewport(const FViewport*);
	// Pop viewport from stack
	void PopViewport();
	// Returns the top viewport
	const FViewport* GetViewport();

	// Push view transform
	void PushViewTransform(const mat4& ViewMat);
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
	void* Alloc(int nBytes, const void* pInitialData = nullptr);
	// Helper: Allocates any type and call it's constructor
	template <typename T> T* Alloc();
	// Helper: Allocates any type and forwards args to its constructor
	template <typename T, typename... TArgs> T* Alloc(TArgs&&... Args);
	// Helper: Allocates any type and call it's constructor
	template <typename T> T* Alloc(int nCount, bool bInitialize);
	// Helper: Allocates an attrib
	FGpuAttrib* AllocAttrib(const FGpuAttrib* pTemplate = nullptr);
	// Helper: Allocates a dynamic buffer
	FGpuBuffer* AllocBuffer(uint32 Usage, int nBytes, const void* pData);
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

protected:
	// Must be 16-byte aligned
	FArrayInplace<mat4, F_RENDERCONTEXT_MAX_MATRICES> m_ViewMatStack;
	FArrayInplace<FViewport, F_RENDERCONTEXT_MAX_VIEWPORTS> m_ViewportStack;
	FBitArrayStatic<F_RENDERCONTEXT_MAX_PASSES> m_BeginBlockActive;

	FGpuContext* m_pGpuContext = nullptr;
	FRenderContextSharedData* m_pSharedData = nullptr;

	FViewFrustum m_ViewFrustum;
	mat4 m_ViewMatInverse;
	mat4 m_ViewProjMat;
	mat4 m_NativeClipSpaceTransform;

	std::atomic<int> m_IncrementalPriority = 0;

	bool m_ViewMatInverse_bDirty = false;
	bool m_ViewProjMat_bDirty = false;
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
