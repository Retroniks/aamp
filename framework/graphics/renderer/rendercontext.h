// ----------------------------------------------------------------
// File: rendercontext.h
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#pragma once

#include <framework/base/types/uniqueptr.h>
#include <framework/base/container/array.h>
#include <framework/base/container/staticstring.h>
#include <framework/base/concurrency/mutex.h>
#include <framework/base/math/mat4.h>
#include <framework/base/math/viewfrustum.h>
#include <framework/base/memory/allocator_linear.h>
#include <framework/graphics/gpu/gpu_types.h>
#include <framework/graphics/gpu/gpu_buffer.h>
#include "viewport.h"

class FColor128f;
class FGpuAttrib;
class FGpuThread;
class FGpuContext;
class FGpuCommand;
class FGpuCommand_Chain;
class FGpuGeometry;
class FGpuFramebuffer;

enum
{
	F_RENDERCONTEXT_MAX_PASSES			= 16,
	F_RENDERCONTEXT_MAX_MATRICES		= 16,
	F_RENDERCONTEXT_MAX_VIEWPORTS		= 16,
};

// ----------------------------------------------------------------
// Class:		UGpuBufferAllocator
// Description: Incremental GPU memory allocator
// ----------------------------------------------------------------
class UGpuBufferAllocator
{
	F_DELETE_COPY_MOVE_ASSIGN(UGpuBufferAllocator);

public:
	UGpuBufferAllocator(FGpuContext*, int VBSize, int IBSize, int CBSize);
	~UGpuBufferAllocator();

	// Clear memory
	void Clear();
	// Allocates a dynamic buffer. Only valid for one frame
	FGpuBuffer* Alloc(class FRenderContext* pRC, FGpuBufferType Type, int ByteWidth);

private:
	FGpuBufferUniquePtr m_VB; // Vertex Buffer
	FGpuBufferUniquePtr m_IB; // Index Buffer
	FGpuBufferUniquePtr m_CB; // Constant Buffer

	FMemoryAllocatorLinear m_VBAllocator;
	FMemoryAllocatorLinear m_IBAllocator;
	FMemoryAllocatorLinear m_CBAllocator;
};

// ----------------------------------------------------------------
// Class:		FRenderPassContext
// Description: N/A
// ----------------------------------------------------------------
class FRenderPassContext
{
	F_DELETE_COPY_MOVE_ASSIGN(FRenderPassContext);

public:
	FRenderPassContext();

	// Returns true if the pass is empty
	bool IsEmpty() const { return m_nCommands == 0; }
	// Returns true if the pass is created
	bool IsCreated() const { return m_nMaxCommands > 0; }
	// Returns true if the pass is submitted for rendering and can not be used
	bool IsSubmitted() const { return m_bSubmitted; }

	// Clear pass
	void Clear();
	// Declare pass
	void Declare(const char* pName, int nMaxCommands, bool bSort);
	// Add command
	void Add(FMemoryAllocatorLinear* pAllocator, FGpuCommand* pCommand);
	// Submit to thread for rendering
	void Submit(FRenderContext*, FGpuThread*, FGpuContext*);

private:
	FStaticString m_Name;
	FMutex m_AllocMutex;
	FGpuCommand** m_ppCommands;

	std::atomic<uint32> m_nCommands;
	uint32 m_nMaxCommands;

	bool m_bSubmitted;
	bool m_bSort;
};

// ----------------------------------------------------------------
// Class:		FRenderContextSharedData
// Description: N/A
// ----------------------------------------------------------------
struct FRenderContextSharedData
{
	FRenderContextSharedData() { }

	FRenderPassContext m_aPasses[F_RENDERCONTEXT_MAX_PASSES];
	FMemoryAllocatorLinear m_Allocator;
	FUniquePtr<UGpuBufferAllocator> m_BufferAllocator;
	void* m_pUserData;
};

// ----------------------------------------------------------------
// Class:		FRenderContext
// Description: N/A
// ----------------------------------------------------------------
class FRenderContext
{
public:
	FRenderContext();
	FRenderContext(const FRenderContext&);
	virtual ~FRenderContext();

	void Create(FGpuContext* pGpuContext, int SysMem, int VertexBufferMem, int IndexBufferMem, int ConstantBufferMem, void* pUserData);
	// Clear after a complete frame
	void Clear();

	// Declare a pass
	void DeclarePass(int iPass, const char* pName, int nMaxCommands, bool bSort);
	// Submit pass to GPU context on calling thread
	void SubmitPass(int iPass, FGpuContext*);
	// Submit pass to GPU thread
	void SubmitPass(int iPass, FGpuThread&, FGpuContext*);
	// Returns true if the specified pass is empty
	bool IsEmptyPass(int iPass) const;

	// Adds a command
	void Add(int iPass, FGpuCommand*);
	// Helper: Adds a clear render target command
	void AddClear(int iPass, int32 Priority, int ClearFlags, const FColor128f& Color, fp32 Depth = 1.0f, uint8 Stencil = 0);
	// Helper: Adds a geometry command
	void AddGeometry(int iPass, int32 Priority, FGpuAttrib* pAttrib, const FGpuGeometry* pGeometry);
	// Helper: Adds a framebuffer command
	void AddFramebuffer(int iPass, int32 Priority, const FGpuFramebuffer*, int iMipLevel = 0);
	// Helper: Adds a page-flip command
	void AddPageFlip(int iPass, int32 Priority);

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
	// Returns the view transform
	const mat4& GetViewTransform();
	// Returns the view transform inverse
	const mat4& GetViewTransformInverse();
	// Returns the view projection transform
	const mat4& GetViewProjectionTransform();
	// Returns the view frustum
	const FViewFrustum& GetViewFrustum();

	// Allocates n bytes
	void* Alloc(int nBytes, const void* pInitialData = nullptr);
	// Helper: Allocates any type and call it's constructor
	template <typename T> T* Alloc();
	// Helper: Allocates any type and call it's constructor
	template <typename T> T* Alloc(int nCount);
	// Helper: Allocates an attrib
	FGpuAttrib* AllocAttrib(const FGpuAttrib* pTemplate = nullptr);
	// Helper: Allocates a dynamic buffer
	FGpuBuffer* AllocBuffer(FGpuBufferType Type, int nBytes, const void* pData);
	// Helper: Allocates a geometry
	FGpuGeometry* AllocGeometry();
	// Helper: Allocates a command chain
	FGpuCommand_Chain* AllocChain(uint16 nMaxCommands);

	// Returns the next sequential priority
	int32 GetNextSequentialPriority(int nIncrements);

	// Returns the last heap usage in bytes
	size_t GetHeapLastUsage() const { return m_pSharedData->m_Allocator.GetBytesAllocated(); }
	// Returns the heap capacity in bytes
	size_t GetHeapCapacity() const { return m_pSharedData->m_Allocator.GetSize(); }

protected:
	// Must be 16-byte aligned
	FArrayInplace<mat4, F_RENDERCONTEXT_MAX_MATRICES> m_ViewMatStack;
	FArrayInplace<FViewport, F_RENDERCONTEXT_MAX_VIEWPORTS> m_ViewportStack;

	std::atomic<uint32> m_IncrementalPriority;
	FRenderContextSharedData* m_pSharedData;

	FViewFrustum m_ViewFrustum;
	mat4 m_ViewMatInverse;
	mat4 m_ViewProjMat;

	bool m_ViewMatInverse_bDirty;
	bool m_ViewProjMat_bDirty;
	bool m_ViewFrustum_bDirty;
	bool m_bFork;
};

// ----------------------------------------------------------------
// Function:	Alloc
// Description: N/A
// ----------------------------------------------------------------
template <typename T>
T* FRenderContext::Alloc()
{
	T* pData = (T*)Alloc(sizeof(T));
	return FPlacementNew<T>(pData);
}

// ----------------------------------------------------------------
// Function:	Alloc
// Description: N/A
// ----------------------------------------------------------------
template <typename T>
T* FRenderContext::Alloc(int nCount)
{
	T* pData = (T*)Alloc(nCount*sizeof(T));

	for (int i = 0; i < nCount; i++)
		FPlacementNew<T>(pData[i]);

	return pData;
}
