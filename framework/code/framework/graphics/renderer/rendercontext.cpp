// ----------------------------------------------------------------
// File: rendercontext.cpp
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#include <framework/base/memory/memory.h>
#include <framework/graphics/gpu/gpu_thread.h>
#include <framework/graphics/gpu/gpu_context.h>
#include <framework/graphics/gpu/gpu_buffer.h>
#include <framework/graphics/gpu/gpu_command.h>
#include <framework/graphics/gpu/gpu_geometry.h>
#include <framework/graphics/gpu/gpu_attribute.h>
#include "rendercontext.h"

// ----------------------------------------------------------------
// Function:	URenderBufferAllocator
// Description:	N/A
// ----------------------------------------------------------------
FGpuBufferAllocator::FGpuBufferAllocator(FGpuContext* pGpuContext, size_t VBSize, size_t IBSize)
{
	const FGpuCapabilities& Capabilities = pGpuContext->GetCapabilities();

	m_IBAllocator.Create(IBSize, nullptr, Capabilities.m_AlignmentIndexBuffer);
	m_VBAllocator.Create(VBSize, nullptr, Capabilities.m_AlignmentVertexBuffer);

	m_pIB = pGpuContext->CreateBuffer({F_GPU_BUFFER_USAGE_INDEX, F_GPU_USAGE_DYNAMIC, IBSize});
	m_pVB = pGpuContext->CreateBuffer({F_GPU_BUFFER_USAGE_VERTEX, F_GPU_USAGE_DYNAMIC, VBSize});

	m_pVBStaging = new uint8 [VBSize];
	m_pIBStaging = new uint8 [IBSize];

	Clear();
}

// ----------------------------------------------------------------
// Function:	~FGpuBufferAllocator
// Description:	N/A
// ----------------------------------------------------------------
FGpuBufferAllocator::~FGpuBufferAllocator()
{
	delete m_pVB;
	delete m_pIB;
	delete[] m_pVBStaging;
	delete[] m_pIBStaging;
}

// ----------------------------------------------------------------
// Function:	Clear
// Description:	N/A
// ----------------------------------------------------------------
void FGpuBufferAllocator::Clear()
{
	m_VBAllocator.Rewind();
	m_IBAllocator.Rewind();
}

// ----------------------------------------------------------------
// Function:	Alloc
// Description:	N/A
// ----------------------------------------------------------------
FGpuBuffer* FGpuBufferAllocator::Alloc(FRenderContext* pRC, uint32 Usage, size_t Size, const void* pData)
{
	if (Usage & F_GPU_BUFFER_USAGE_INDEX)
	{
		size_t Offset = size_t(m_IBAllocator.Alloc(Size));
		if (pData)
			FMemory::Copy(m_pIBStaging + Offset, pData, Size);
		return pRC->Alloc<FGpuBufferView>(m_pIB, Offset, size_t(Size));
	}
	if (Usage & F_GPU_BUFFER_USAGE_VERTEX)
	{
		size_t Offset = size_t(m_VBAllocator.Alloc(Size));
		if (pData)
			FMemory::Copy(m_pVBStaging + Offset, pData, Size);
		return pRC->Alloc<FGpuBufferView>(m_pVB, Offset, size_t(Size));
	}
	F_ASSERT(false);
	return nullptr;
}

// ----------------------------------------------------------------
// Function:	FlushUploads
// Description:	Upload accumulated staging data to GPU
// ----------------------------------------------------------------
void FGpuBufferAllocator::FlushUploads(FGpuContext* pGpuContext)
{
	const size_t VBUsed = m_VBAllocator.GetBytesAllocated();
	const size_t IBUsed = m_IBAllocator.GetBytesAllocated();

	if (VBUsed > 0)
		pGpuContext->GetTransferManager()->UploadBufferData(m_pVB, m_pVBStaging, VBUsed, 0, true);
	if (IBUsed > 0)
		pGpuContext->GetTransferManager()->UploadBufferData(m_pIB, m_pIBStaging, IBUsed, 0, true);
}

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

// ----------------------------------------------------------------
// Function:	Clear
// Description:	N/A
// ----------------------------------------------------------------
void FRenderPassContext::Clear()
{
	m_ppCommands.store(nullptr, std::memory_order_relaxed);
	m_nCommands.store(0, std::memory_order_relaxed);
	m_nNonBarrierCommands.store(0, std::memory_order_relaxed);
	m_bSubmitted = false;
}

// ----------------------------------------------------------------
// Function:	Declare
// Description:	N/A
// ----------------------------------------------------------------
void FRenderPassContext::Declare(const char* pName, int nMaxCommands, bool bSort)
{
	F_ASSERT_MSG(!IsCreated(), "Pass already created");

	Clear();

	m_Name = pName;
	m_bSort = bSort;
	m_nMaxCommands = nMaxCommands;
}

// ----------------------------------------------------------------
// Function:	Add
// Description:	N/A
// ----------------------------------------------------------------
void FRenderPassContext::Add(FMemoryAllocatorLinear* pAllocator, const FGpuCommand* pCommand)
{
	F_ASSERT(IsCreated());
	F_ASSERT(!IsSubmitted());
	F_ASSERT_MSG(m_nCommands.load(std::memory_order_relaxed) < m_nMaxCommands, "Max render commands reached");

	const uint32 iCommand = m_nCommands.fetch_add(1, std::memory_order_relaxed);

	if (pCommand->m_Type != F_GPU_COMMAND_BEGIN_RENDER && pCommand->m_Type != F_GPU_COMMAND_END_RENDER)
		m_nNonBarrierCommands.fetch_add(1, std::memory_order_relaxed);

	if (iCommand >= m_nMaxCommands)
	{
		FLog::Warning("FRenderPassContext: Command buffer full (%s)", m_Name.GetPtr());
		return;
	}

	const FGpuCommand** pCommands = m_ppCommands.load(std::memory_order_acquire);
	if (pCommands == nullptr)
	{
		F_CRITICAL_SECTION_SCOPE(m_AllocMutex);
		pCommands = m_ppCommands.load(std::memory_order_relaxed);
		if (pCommands == nullptr)
		{
			pCommands = (const FGpuCommand**)pAllocator->Alloc(sizeof(FGpuCommand*) * m_nMaxCommands);
			m_ppCommands.store(pCommands, std::memory_order_release);
		}
	}

	pCommands[iCommand] = pCommand;
}

// ----------------------------------------------------------------
// Function:	Submit
// Description:	N/A
// ----------------------------------------------------------------
void FRenderPassContext::Submit(FRenderContext* pRC, FGpuThread* pGpuThread, FGpuContext* pGpuContext)
{
	F_ASSERT(IsCreated());

	const uint32 nCommands = m_nCommands.load(std::memory_order_relaxed);
	if (nCommands > 0)
	{
		FGpuCommandBufferDesc* pCommandBufferDesc = pRC->Alloc<FGpuCommandBufferDesc>();
		pCommandBufferDesc->m_ppCommands = m_ppCommands.load(std::memory_order_relaxed);
		pCommandBufferDesc->m_nCommands = nCommands;
		pCommandBufferDesc->m_Flags = m_bSort ? F_GPU_CMDBUFFERFLAG_SORT : 0;

		if (pGpuThread)
			pGpuThread->Submit(pGpuContext, pCommandBufferDesc);
		else
			pGpuContext->Dispatch(*pCommandBufferDesc);
	}

	m_bSubmitted = true;
}

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

// ----------------------------------------------------------------
// Function:	FRenderContext
// Description:	N/A
// ----------------------------------------------------------------
FRenderContext::FRenderContext()
{
}

// ----------------------------------------------------------------
// Function:	FRenderContext
// Description:	N/A
// ----------------------------------------------------------------
FRenderContext::FRenderContext(const FRenderContext& RC)
{
	// Manual copy constructor since std::atomic deletes the default
	m_ViewTransformStack = RC.m_ViewTransformStack;
	m_ViewportStack = RC.m_ViewportStack;
	for (int i = 0; i < F_RENDERCONTEXT_MAX_PASSES; i++)
		m_BeginStack[i] = RC.m_BeginStack[i];

	m_pGpuContext = RC.m_pGpuContext;
	m_pSharedData = RC.m_pSharedData;

	m_ViewFrustum = RC.m_ViewFrustum;
	m_ViewTransformInverse = RC.m_ViewTransformInverse;
	m_ViewProjectionTransform = RC.m_ViewProjectionTransform;
	m_NativeClipSpaceTransform = RC.m_NativeClipSpaceTransform;

	m_ViewTransformInverse_bDirty = RC.m_ViewTransformInverse_bDirty;
	m_ViewProjectionTransform_bDirty = RC.m_ViewProjectionTransform_bDirty;
	m_ViewFrustum_bDirty = RC.m_ViewFrustum_bDirty;

	m_IncrementalPriority.store(RC.m_IncrementalPriority.load(std::memory_order_relaxed), std::memory_order_relaxed);

	m_bFork = true;
}

// ----------------------------------------------------------------
// Function:	~FRenderContext
// Description:	N/A
// ----------------------------------------------------------------
FRenderContext::~FRenderContext()
{
	if (!m_bFork)
		delete m_pSharedData;
}

// ----------------------------------------------------------------
// Function:	Create
// Description:	N/A
// ----------------------------------------------------------------
void FRenderContext::Create(FGpuContext* pGpuContext, int SysMem, int VertexBufferMem, int IndexBufferMem, void* pUserData)
{
	F_ASSERT(m_pSharedData == nullptr);

	m_pGpuContext = pGpuContext;
	m_pSharedData = new FRenderContextSharedData;
	m_pSharedData->m_pUserData = pUserData;
	m_pSharedData->m_BufferAllocator.Reset(new FGpuBufferAllocator(pGpuContext, VertexBufferMem, IndexBufferMem));
	m_pSharedData->m_Allocator.Create(SysMem, 16);
	m_NativeClipSpaceTransform = pGpuContext->GetTransforms().m_NativeClipSpaceTransform;
}

// ----------------------------------------------------------------
// Function:	DeclarePass
// Description:	N/A
// ----------------------------------------------------------------
void FRenderContext::DeclarePass(int iPass, const char* pName, int nMaxCommands, bool bSort)
{
	F_ASSERT(!m_bFork);
	F_ASSERT(iPass >= 0 && iPass < F_RENDERCONTEXT_MAX_PASSES);

	m_pSharedData->m_aPasses[iPass].Declare(pName, nMaxCommands, bSort);
}

// ----------------------------------------------------------------
// Function:	Clear
// Description:	N/A
// ----------------------------------------------------------------
void FRenderContext::Clear()
{
	m_ViewTransformStack.Clear();
	m_ViewportStack.Clear();
	for (int i = 0; i < F_RENDERCONTEXT_MAX_PASSES; i++)
		m_BeginStack[i].Clear();
	m_ViewFrustum_bDirty = true;
	m_ViewProjectionTransform_bDirty = true;
	m_ViewTransformInverse_bDirty = true;
	m_IncrementalPriority.store(1, std::memory_order_relaxed);

	if (!m_bFork && m_pSharedData)
	{
		m_pSharedData->m_Allocator.Rewind();
		m_pSharedData->m_BufferAllocator->Clear();

		for (int i = 0; i < F_RENDERCONTEXT_MAX_PASSES; i++)
			m_pSharedData->m_aPasses[i].Clear();
	}
}

// ----------------------------------------------------------------
// Function:	SubmitPass
// Description:	N/A
// ----------------------------------------------------------------
void FRenderContext::SubmitPass(int iPass)
{
	F_ASSERT(!m_bFork);
	F_ASSERT(iPass >= 0 && iPass < F_RENDERCONTEXT_MAX_PASSES);
	F_ASSERT_MSG(m_BeginStack[iPass].IsEmpty(), "BeginRender without matching EndRender on this pass");

	m_pSharedData->m_BufferAllocator->FlushUploads(m_pGpuContext);
	m_pSharedData->m_aPasses[iPass].Submit(this, nullptr, m_pGpuContext);
}

// ----------------------------------------------------------------
// Function:	SubmitPass
// Description:	N/A
// ----------------------------------------------------------------
void FRenderContext::SubmitPass(int iPass, FGpuThread& rGpuThread)
{
	F_ASSERT(!m_bFork);
	F_ASSERT(iPass >= 0 && iPass < F_RENDERCONTEXT_MAX_PASSES);
	F_ASSERT_MSG(m_BeginStack[iPass].IsEmpty(), "BeginRender without matching EndRender on this pass");

	m_pSharedData->m_BufferAllocator->FlushUploads(m_pGpuContext);
	m_pSharedData->m_aPasses[iPass].Submit(this, &rGpuThread, m_pGpuContext);
}

// ----------------------------------------------------------------
// Function:	IsEmptyPass
// Description:	N/A
// ----------------------------------------------------------------
bool FRenderContext::IsEmptyPass(int iPass) const
{
	F_ASSERT(iPass >= 0 && iPass < F_RENDERCONTEXT_MAX_PASSES);

	const FRenderPassContext& Pass = m_pSharedData->m_aPasses[iPass];

	return !Pass.IsCreated() || Pass.IsEmpty();
}

// ----------------------------------------------------------------
// Function:	IsValidPass
// Description:	N/A
// ----------------------------------------------------------------
bool FRenderContext::IsValidPass(int iPass) const
{
	F_ASSERT(iPass >= 0 && iPass < F_RENDERCONTEXT_MAX_PASSES);

	return m_pSharedData->m_aPasses[iPass].HasContent();
}

// ----------------------------------------------------------------
// Function:	Add
// Description:	N/A
// ----------------------------------------------------------------
void FRenderContext::Add(int iPass, FGpuCommand* pCommand)
{
	F_ASSERT(iPass >= 0 && iPass < F_RENDERCONTEXT_MAX_PASSES);

	if (m_ViewportStack.IsNonEmpty())
	{
		const FViewport* pViewport = GetViewport();

		const ivec2& ViewportPos = pViewport->GetPosition();
		const ivec2& ViewportDim = pViewport->GetDimensions();

		pCommand->SetViewport(uint16(ViewportPos.x), uint16(ViewportPos.y), uint16(ViewportDim.x), uint16(ViewportDim.y));
	}
	else
	{
		pCommand->ClearViewport();
	}

	if (m_pCaptureChain[iPass] != nullptr)
		m_pCaptureChain[iPass]->Add(pCommand);
	else
		m_pSharedData->m_aPasses[iPass].Add(&m_pSharedData->m_Allocator, pCommand);
}

// ----------------------------------------------------------------
// Function:	BeginRender
// Description:	N/A
// ----------------------------------------------------------------
void FRenderContext::BeginRender(int iPass, const FGpuFramebuffer* pFramebuffer, int iMipLevel, int ClearFlags, const FColor128Linear& ClearColor, float32 ClearDepth, uint8 ClearStencil)
{
	F_ASSERT(pFramebuffer != nullptr);

	AddBeginRender(iPass, pFramebuffer, iMipLevel, nullptr, ClearFlags, ClearColor, ClearDepth, ClearStencil);
}

// ----------------------------------------------------------------
// Function:	BeginRenderSwapchain
// Description:	N/A
// ----------------------------------------------------------------
void FRenderContext::BeginRenderSwapchain(int iPass, const FGpuSwapchainDesc* pDesc, int ClearFlags, const FColor128Linear& ClearColor, float32 ClearDepth, uint8 ClearStencil)
{
	const FGpuSwapchainDesc* pFrameDesc = pDesc != nullptr ? Alloc<FGpuSwapchainDesc>(*pDesc) : nullptr;

	AddBeginRender(iPass, nullptr, 0, pFrameDesc, ClearFlags, ClearColor, ClearDepth, ClearStencil);
}

// ----------------------------------------------------------------
// Function:	EndRender
// Description:	N/A
// ----------------------------------------------------------------
void FRenderContext::EndRender(int iPass)
{
	F_ASSERT(iPass >= 0 && iPass < F_RENDERCONTEXT_MAX_PASSES);

	FArrayInplace<FBeginRenderState, 4>& rStack = m_BeginStack[iPass];
	F_ASSERT_MSG(rStack.IsNonEmpty(), "EndRender called without matching BeginRender on this pass");

	FGpuCommand_EndRender* pCommand = Alloc<FGpuCommand_EndRender>();
	Add(iPass, pCommand);

	rStack.PopBack();

	// Resume the outer block that was suspended by the matching BeginRender
	if (rStack.IsNonEmpty())
	{
		const FBeginRenderState& rOuter = rStack.GetLast();
		FGpuCommand_BeginRender* pResumeCmd = Alloc<FGpuCommand_BeginRender>();
		pResumeCmd->SetFramebuffer(rOuter.m_pFramebuffer);
		pResumeCmd->m_ColorAttachmentMipLevel = uint8(rOuter.m_MipLevel);
		pResumeCmd->m_ClearFlags = uint8(F_GPU_LOAD_COLOR | F_GPU_LOAD_DEPTH | F_GPU_LOAD_STENCIL);
		pResumeCmd->m_Depth = 1.0f;
		pResumeCmd->m_Stencil = 0;
		Add(iPass, pResumeCmd);
	}
}

// ----------------------------------------------------------------
// Function:	EndFrame
// Description:	N/A
// ----------------------------------------------------------------
void FRenderContext::EndFrame(int iPass)
{
	F_ASSERT(iPass >= 0 && iPass < F_RENDERCONTEXT_MAX_PASSES);

	FGpuCommand_EndFrame* pCommand = Alloc<FGpuCommand_EndFrame>();
	Add(iPass, pCommand);
}

// ----------------------------------------------------------------
// Function:	BeginChain
// Description:	N/A
// ----------------------------------------------------------------
void FRenderContext::BeginChain(int iPass, uint16 nMaxCommands)
{
	F_ASSERT(iPass >= 0 && iPass < F_RENDERCONTEXT_MAX_PASSES);
	F_ASSERT_MSG(m_pCaptureChain[iPass] == nullptr, "Nested command capture on the same pass is not supported");

	m_pCaptureChain[iPass] = AllocChain(nMaxCommands);
}

// ----------------------------------------------------------------
// Function:	EndChain
// Description:	N/A
// ----------------------------------------------------------------
void FRenderContext::EndChain(int iPass)
{
	F_ASSERT(iPass >= 0 && iPass < F_RENDERCONTEXT_MAX_PASSES);
	F_ASSERT_MSG(m_pCaptureChain[iPass] != nullptr, "EndChain called without matching BeginChain");

	FGpuCommand_Chain* pChain = m_pCaptureChain[iPass];
	m_pCaptureChain[iPass] = nullptr;
	m_pSharedData->m_aPasses[iPass].Add(&m_pSharedData->m_Allocator, pChain);
}

// ----------------------------------------------------------------
// Function:	RenderGeometryInternal
// Description:	N/A
// ----------------------------------------------------------------
static void RenderGeometryInternal(FRenderContext* pRC, int iPass, int Priority, const FGpuGraphicsAttrib* pAttrib, const FGpuGeometry* pGeometry, uint32 nInstances, uint32 iFirstInstance, int CloneFlags, uint32 BarrierFlags)
{
	if (CloneFlags & F_RENDERCONTEXT_CLONE_ATTRIB)
		pAttrib = pRC->AllocGraphicsAttrib(pAttrib);
	if (CloneFlags & F_RENDERCONTEXT_CLONE_GEOMETRY)
		pGeometry = pRC->Alloc<FGpuGeometry>(*pGeometry);

	FGpuCommand_Geometry* pCommand = pRC->Alloc<FGpuCommand_Geometry>();
	pCommand->SetGraphicsAttrib(pAttrib);
	pCommand->SetPriority(Priority);
	pCommand->SetGeometry(pGeometry);
	pCommand->m_nInstances = nInstances;
	pCommand->m_iFirstInstance = iFirstInstance;
	pCommand->m_BarrierFlags = BarrierFlags;

	pRC->Add(iPass, pCommand);
}

// ----------------------------------------------------------------
// Function:	RenderGeometry
// Description:	N/A
// ----------------------------------------------------------------
void FRenderContext::RenderGeometry(int iPass, int Priority, const FGpuGraphicsAttrib* pAttrib, const FGpuGeometry* pGeometry, int CloneFlags, uint32 BarrierFlags)
{
	RenderGeometryInternal(this, iPass, Priority, pAttrib, pGeometry, 1, 0, CloneFlags, BarrierFlags);
}

// ----------------------------------------------------------------
// Function:	RenderGeometryInstanced
// Description:	N/A
// ----------------------------------------------------------------
void FRenderContext::RenderGeometryInstanced(int iPass, int Priority, const FGpuGraphicsAttrib* pAttrib, const FGpuGeometry* pGeometry, uint32 nInstances, uint32 iFirstInstance, int CloneFlags, uint32 BarrierFlags)
{
	RenderGeometryInternal(this, iPass, Priority, pAttrib, pGeometry, nInstances, iFirstInstance, CloneFlags, BarrierFlags);
}

// ----------------------------------------------------------------
// Function:	RenderGeometryIndirect
// Description:	Adds an indirect geometry command; draw args come from pIndirectBuffer
// ----------------------------------------------------------------
void FRenderContext::RenderGeometryIndirect(int iPass, int Priority, const FGpuGraphicsAttrib* pAttrib, const FGpuGeometry* pGeometry, FGpuBuffer* pIndirectBuffer, uint32 nDrawCount, uint32 IndirectOffset, uint32 BarrierFlags)
{
	F_ASSERT(pIndirectBuffer != nullptr);
	F_ASSERT(pIndirectBuffer->GetUsage() & F_GPU_BUFFER_USAGE_INDIRECT);
	F_ASSERT(IndirectOffset <= pIndirectBuffer->GetSize());

	FGpuCommand_Geometry* pCommand = Alloc<FGpuCommand_Geometry>();
	pCommand->SetGraphicsAttrib(pAttrib);
	pCommand->SetPriority(Priority);
	pCommand->SetGeometry(pGeometry);
	pCommand->m_pIndirectBuffer = pIndirectBuffer;
	pCommand->m_nDrawCount = nDrawCount;
	pCommand->m_IndirectOffset = IndirectOffset;
	pCommand->m_BarrierFlags = BarrierFlags;

	Add(iPass, pCommand);
}

// ----------------------------------------------------------------
// Function:	DispatchCompute
// Description:	Adds a compute dispatch command
// ----------------------------------------------------------------
void FRenderContext::DispatchCompute(int iPass, const FGpuComputeAttrib* pAttrib, uint32 GroupCountX, uint32 GroupCountY, uint32 GroupCountZ, uint32 BarrierFlags)
{
	F_ASSERT(pAttrib != nullptr);

	FGpuCommand_DispatchCompute* pCommand = Alloc<FGpuCommand_DispatchCompute>();
	pCommand->m_pComputeAttrib = pAttrib;
	pCommand->m_BarrierFlags = BarrierFlags;
	pCommand->m_GroupCountX = GroupCountX;
	pCommand->m_GroupCountY = GroupCountY;
	pCommand->m_GroupCountZ = GroupCountZ;

	Add(iPass, pCommand);
}

// ----------------------------------------------------------------
// Function:	DispatchComputeIndirect
// Description:	Adds an indirect compute dispatch command
// ----------------------------------------------------------------
void FRenderContext::DispatchComputeIndirect(int iPass, const FGpuComputeAttrib* pAttrib, FGpuBuffer* pIndirectBuffer, uint32 IndirectOffset, uint32 BarrierFlags)
{
	F_ASSERT(pAttrib != nullptr);
	F_ASSERT(pIndirectBuffer != nullptr);
	F_ASSERT(pIndirectBuffer->GetUsage() & F_GPU_BUFFER_USAGE_INDIRECT);
	F_ASSERT(IndirectOffset <= pIndirectBuffer->GetSize());
	F_ASSERT(sizeof(FGpuIndirectDispatchArgs) <= pIndirectBuffer->GetSize() - IndirectOffset);

	F_UNUSED size_t ResolvedOffset = IndirectOffset;
	for (const FGpuBuffer* pBuffer = pIndirectBuffer; pBuffer != nullptr; pBuffer = pBuffer->GetReferenceBuffer())
		ResolvedOffset += pBuffer->GetOffset();
	F_ASSERT((ResolvedOffset & 3) == 0);
	F_ASSERT(ResolvedOffset <= uint32(-1));

	FGpuCommand_DispatchCompute* pCommand = Alloc<FGpuCommand_DispatchCompute>();
	pCommand->m_pComputeAttrib = pAttrib;
	pCommand->m_BarrierFlags = BarrierFlags;
	pCommand->m_pIndirectBuffer = pIndirectBuffer;
	pCommand->m_IndirectOffset = IndirectOffset;

	Add(iPass, pCommand);
}

// ----------------------------------------------------------------
// Function:	PushViewTransform
// Description:	N/A
// ----------------------------------------------------------------
void FRenderContext::PushViewTransform(const mat4& ViewTransform)
{
	m_ViewTransformStack.PushBack(ViewTransform);
	m_ViewTransformInverse_bDirty = true;
	m_ViewProjectionTransform_bDirty = true;
	m_ViewFrustum_bDirty = true;
}

// ----------------------------------------------------------------
// Function:	PopViewTransform
// Description:	N/A
// ----------------------------------------------------------------
void FRenderContext::PopViewTransform()
{
	m_ViewTransformStack.PopBack();
	m_ViewTransformInverse_bDirty = true;
	m_ViewProjectionTransform_bDirty = true;
	m_ViewFrustum_bDirty = true;
}

// ----------------------------------------------------------------
// Function:	GetViewPosition
// Description:	N/A
// ----------------------------------------------------------------
vec3 FRenderContext::GetViewPosition()
{
	return GetViewTransformInverse().GetTranslation();
}

// ----------------------------------------------------------------
// Function:	GetProjectionTransform
// Description:	N/A
// ----------------------------------------------------------------
mat4 FRenderContext::GetProjectionTransform()
{
	return m_NativeClipSpaceTransform * GetViewport()->GetProjectionTransform();
}

// ----------------------------------------------------------------
// Function:	GetViewTransform
// Description:	N/A
// ----------------------------------------------------------------
const mat4& FRenderContext::GetViewTransform()
{
	return m_ViewTransformStack.GetLast();
}

// ----------------------------------------------------------------
// Function:	GetViewTransformInverse
// Description:	N/A
// ----------------------------------------------------------------
const mat4& FRenderContext::GetViewTransformInverse()
{
	if (m_ViewTransformInverse_bDirty)
	{
		m_ViewTransformInverse = GetViewTransform();
		m_ViewTransformInverse.InverseOrthogonal();
		m_ViewTransformInverse_bDirty = false;
	}

	return m_ViewTransformInverse;
}

// ----------------------------------------------------------------
// Function:	GetViewProjectionTransform
// Description:	N/A
// ----------------------------------------------------------------
const mat4& FRenderContext::GetViewProjectionTransform()
{
	if (m_ViewProjectionTransform_bDirty)
	{
		const mat4 ProjectionTransform = GetProjectionTransform();
		const mat4& ViewTransform = GetViewTransform();

		m_ViewProjectionTransform = ProjectionTransform * ViewTransform;
		m_ViewProjectionTransform_bDirty = false;
	}

	return m_ViewProjectionTransform;
}

// ----------------------------------------------------------------
// Function:	GetViewFrustum
// Description:	N/A
// ----------------------------------------------------------------
const FViewFrustum& FRenderContext::GetViewFrustum()
{
	if (m_ViewFrustum_bDirty)
	{
		m_ViewFrustum.Extract(GetViewProjectionTransform(), GetViewPosition());
		m_ViewFrustum_bDirty = false;
	}

	return m_ViewFrustum;
}

// ----------------------------------------------------------------
// Function:	PushViewport
// Description:	N/A
// ----------------------------------------------------------------
void FRenderContext::PushViewport(const FViewport& Viewport)
{
	m_ViewportStack.PushBack(Viewport);
	m_ViewProjectionTransform_bDirty = true;
	m_ViewFrustum_bDirty = true;
}

// ----------------------------------------------------------------
// Function:	PushViewport
// Description:	N/A
// ----------------------------------------------------------------
void FRenderContext::PushViewport(const FViewport* pViewport)
{
	PushViewport(*pViewport);
}

// ----------------------------------------------------------------
// Function:	PopViewport
// Description:	N/A
// ----------------------------------------------------------------
void FRenderContext::PopViewport()
{
	m_ViewportStack.PopBack();
	m_ViewProjectionTransform_bDirty = true;
}

// ----------------------------------------------------------------
// Function:	GetViewport
// Description:	N/A
// ----------------------------------------------------------------
const FViewport* FRenderContext::GetViewport()
{
	return &m_ViewportStack.GetLast();
}

// ----------------------------------------------------------------
// Function:	Alloc
// Description:	N/A
// ----------------------------------------------------------------
void* FRenderContext::Alloc(size_t nBytes, const void* pInitialData)
{
	void* pSysMem = m_pSharedData->m_Allocator.Alloc(nBytes);

	if (pInitialData)
		FMemory::Copy(pSysMem, pInitialData, nBytes);

	return pSysMem;
}

// ----------------------------------------------------------------
// Function:	AllocGraphicsAttrib
// Description:	N/A
// ----------------------------------------------------------------
FGpuGraphicsAttrib* FRenderContext::AllocGraphicsAttrib(const FGpuGraphicsAttrib* pTemplate)
{
	if (pTemplate)
	{
		FGpuGraphicsAttrib* pAttrib = Alloc<FGpuGraphicsAttrib>(*pTemplate);

		// Clone shader constant data
		for (int i = 0; i < F_GPU_MAX_CONSTANT_BINDINGS; i++)
		{
			FGpuShaderConstants& rShaderConstants = pAttrib->m_ShaderConstants[i];

			if (rShaderConstants.m_pData != nullptr)
				rShaderConstants.m_pData = Alloc(rShaderConstants.m_Size, rShaderConstants.m_pData);
		}

		return pAttrib;
	}
	else
	{
		return Alloc<FGpuGraphicsAttrib>();
	}
}

// ----------------------------------------------------------------
// Function:	AllocComputeAttrib
// Description:	N/A
// ----------------------------------------------------------------
FGpuComputeAttrib* FRenderContext::AllocComputeAttrib(const FGpuComputeAttrib* pTemplate)
{
	if (pTemplate)
	{
		FGpuComputeAttrib* pAttrib = Alloc<FGpuComputeAttrib>(*pTemplate);

		// Clone shader constant data
		for (int i = 0; i < F_GPU_MAX_CONSTANT_BINDINGS; i++)
		{
			FGpuShaderConstants& rShaderConstants = pAttrib->m_ShaderConstants[i];

			if (rShaderConstants.m_pData != nullptr)
				rShaderConstants.m_pData = Alloc(rShaderConstants.m_Size, rShaderConstants.m_pData);
		}

		return pAttrib;
	}
	else
	{
		return Alloc<FGpuComputeAttrib>();
	}
}

// ----------------------------------------------------------------
// Function:	AllocBuffer
// Description:	N/A
// ----------------------------------------------------------------
FGpuBuffer* FRenderContext::AllocBuffer(uint32 Usage, size_t nBytes, const void* pData)
{
	return m_pSharedData->m_BufferAllocator->Alloc(this, Usage, nBytes, pData);
}

// ----------------------------------------------------------------
// Function:	AllocGeometry
// Description:	N/A
// ----------------------------------------------------------------
FGpuGeometry* FRenderContext::AllocGeometry()
{
	return Alloc<FGpuGeometry>();
}

// ----------------------------------------------------------------
// Function:	AllocChain
// Description:	N/A
// ----------------------------------------------------------------
FGpuCommand_Chain* FRenderContext::AllocChain(uint16 nMaxCommands)
{
	FGpuCommand_Chain* pChain = Alloc<FGpuCommand_Chain>();
	pChain->m_nCommands = 0;
	pChain->m_ppCommands = (const FGpuCommand**)Alloc(nMaxCommands * sizeof(FGpuCommand*));
	pChain->m_nMaxCommands = nMaxCommands;
	return pChain;
}

// ----------------------------------------------------------------
// Function:	GetNextSequentialPriority
// Description:	N/A
// ----------------------------------------------------------------
int FRenderContext::GetNextSequentialPriority(int nIncrements)
{
	return m_IncrementalPriority.fetch_add(nIncrements, std::memory_order_relaxed);
}

// ----------------------------------------------------------------
// Function:	AddBeginRender
// Description:	N/A
// ----------------------------------------------------------------
void FRenderContext::AddBeginRender(int iPass, const FGpuFramebuffer* pFramebuffer, int iMipLevel, const FGpuSwapchainDesc* pSwapchainDesc, int ClearFlags, const FColor128Linear& ClearColor, float32 ClearDepth, uint8 ClearStencil)
{
	F_ASSERT(iPass >= 0 && iPass < F_RENDERCONTEXT_MAX_PASSES);

	FArrayInplace<FBeginRenderState, 4>& rStack = m_BeginStack[iPass];

	// If a block is already active, suspend it by emitting an implicit End. It will be resumed in EndRender
	if (rStack.IsNonEmpty())
	{
		FGpuCommand_EndRender* pSuspendCmd = Alloc<FGpuCommand_EndRender>();
		Add(iPass, pSuspendCmd);
	}

	rStack.PushBack({ pFramebuffer, iMipLevel });

	FGpuCommand_BeginRender* pCommand = Alloc<FGpuCommand_BeginRender>();
	pCommand->SetFramebuffer(pFramebuffer);
	pCommand->m_pSwapchainDesc = pSwapchainDesc;
	pCommand->m_ColorAttachmentMipLevel = uint8(iMipLevel);
	pCommand->m_ClearFlags = uint8(ClearFlags);
	pCommand->m_Color = ClearColor;
	pCommand->m_Depth = ClearDepth;
	pCommand->m_Stencil = ClearStencil;

	Add(iPass, pCommand);
}
