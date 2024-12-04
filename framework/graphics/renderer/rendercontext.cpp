// ----------------------------------------------------------------
// File: rendercontext.cpp
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#include <framework/graphics/gpu/gpu_thread.h>
#include <framework/graphics/gpu/gpu_context.h>
#include <framework/graphics/gpu/gpu_command.h>
#include <framework/graphics/gpu/gpu_geometry.h>
#include <framework/graphics/gpu/gpu_attribute.h>
#include "rendercontext.h"

// ----------------------------------------------------------------
// Function:	URenderBufferAllocator
// Description: N/A
// ----------------------------------------------------------------
UGpuBufferAllocator::UGpuBufferAllocator(FGpuContext* pGpuContext, int VBSize, int IBSize, int CBSize)
{
	const int IBAlign = pGpuContext->GetCapability(F_GPU_CAPABILITY_ALIGNMENT_INDEXBUFFER);
	const int VBAlign = pGpuContext->GetCapability(F_GPU_CAPABILITY_ALIGNMENT_VERTEXBUFFER);
	const int CBAlign = pGpuContext->GetCapability(F_GPU_CAPABILITY_ALIGNMENT_CONSTANTBUFFER);

	m_IBAllocator.Create(IBSize, nullptr, IBAlign);
	m_VBAllocator.Create(VBSize, nullptr, VBAlign);
	m_CBAllocator.Create(CBSize, nullptr, CBAlign);

	m_IB = FGpuBuffer::NewUniquePtr();
	m_VB = FGpuBuffer::NewUniquePtr();
	m_CB = FGpuBuffer::NewUniquePtr();

	m_IB->Create(F_GPU_BUFFER_INDEX, F_GPU_USAGE_DYNAMIC, IBSize);
	m_VB->Create(F_GPU_BUFFER_VERTEX, F_GPU_USAGE_DYNAMIC, VBSize);
	m_CB->Create(F_GPU_BUFFER_CONSTANT, F_GPU_USAGE_DYNAMIC, CBSize);

	Clear();
}

// ----------------------------------------------------------------
// Function:	~URenderBufferAllocator
// Description: N/A
// ----------------------------------------------------------------
UGpuBufferAllocator::~UGpuBufferAllocator()
{
}

// ----------------------------------------------------------------
// Function:	Clear
// Description: N/A
// ----------------------------------------------------------------
void UGpuBufferAllocator::Clear()
{
	m_VBAllocator.Rewind();
	m_IBAllocator.Rewind();
	m_CBAllocator.Rewind();
}

// ----------------------------------------------------------------
// Function:	Alloc
// Description: N/A
// ----------------------------------------------------------------
FGpuBuffer* UGpuBufferAllocator::Alloc(FRenderContext* pRC, FGpuBufferType Type, int Size)
{
	FGpuBuffer* pBuffer = FGpuBuffer::PlacementNew(pRC->Alloc(sizeof(FGpuBuffer)));

	switch (Type)
	{
		case F_GPU_BUFFER_INDEX:
			pBuffer->Create(m_IB.GetPtr(), (int)(pint)m_IBAllocator.Alloc(Size), Size);
			break;
		case F_GPU_BUFFER_VERTEX:
			pBuffer->Create(m_VB.GetPtr(), (int)(pint)m_VBAllocator.Alloc(Size), Size);
			break;
		case F_GPU_BUFFER_CONSTANT:
			pBuffer->Create(m_CB.GetPtr(), (int)(pint)m_CBAllocator.Alloc(Size), Size);
			break;
		default:
			break;
	}

	return pBuffer;
}

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

// ----------------------------------------------------------------
// Function:	FRenderPassContext
// Description: N/A
// ----------------------------------------------------------------
FRenderPassContext::FRenderPassContext()
{
	m_ppCommands = nullptr;
	m_nCommands = 0;
	m_nMaxCommands = 0;
	m_bSubmitted = false;
	m_bSort = false;
}

// ----------------------------------------------------------------
// Function:	Clear
// Description: N/A
// ----------------------------------------------------------------
void FRenderPassContext::Clear()
{
	m_ppCommands = nullptr;
	m_nCommands = 0;
	m_bSubmitted = false;
}

// ----------------------------------------------------------------
// Function:	Declare
// Description: N/A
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
// Description: N/A
// ----------------------------------------------------------------
void FRenderPassContext::Add(FMemoryAllocatorLinear* pAllocator, FGpuCommand* pCommand)
{
	F_ASSERT(IsCreated());
	F_ASSERT(!IsSubmitted());
	F_ASSERT_MSG(m_nCommands < m_nMaxCommands, "Max render commands reached");

	const uint32 iCommand = m_nCommands++;

	if (iCommand >= m_nMaxCommands)
	{
		FLog::Warning("FRenderPassContext: Command buffer full (%s)", m_Name.GetPtr());
		return;
	}

	if (m_ppCommands == nullptr)
	{
		F_CRITICAL_SECTION_SCOPE(m_AllocMutex);
		if (m_ppCommands == nullptr)
			m_ppCommands = (FGpuCommand**)pAllocator->Alloc(sizeof(FGpuCommand*) * m_nMaxCommands);
	}

	m_ppCommands[iCommand] = pCommand;
}

// ----------------------------------------------------------------
// Function:	Submit
// Description: N/A
// ----------------------------------------------------------------
void FRenderPassContext::Submit(FRenderContext* pRC, FGpuThread* pGpuThread, FGpuContext* pGpuContext)
{
	F_ASSERT(IsCreated());

	if (m_nCommands > 0)
	{
		FGpuCommandBufferDesc* pCommandBufferDesc = pRC->Alloc<FGpuCommandBufferDesc>();
		pCommandBufferDesc->m_ppCommands = m_ppCommands;
		pCommandBufferDesc->m_nCommands = m_nCommands;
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
// Description: N/A
// ----------------------------------------------------------------
FRenderContext::FRenderContext()
{
	m_bFork = false;
	m_pSharedData = nullptr;

	Clear();
}

// ----------------------------------------------------------------
// Function:	FRenderContext
// Description: N/A
// ----------------------------------------------------------------
FRenderContext::FRenderContext(const FRenderContext& RC)
{
	// Manual copy constructor since std::atomic deletes the default
	m_ViewMatStack = RC.m_ViewMatStack;
	m_ViewportStack = RC.m_ViewportStack;

	m_IncrementalPriority = RC.m_IncrementalPriority.load();
	m_pSharedData = RC.m_pSharedData;

	m_ViewFrustum = RC.m_ViewFrustum;
	m_ViewMatInverse = RC.m_ViewMatInverse;
	m_ViewProjMat = RC.m_ViewProjMat;

	m_ViewMatInverse_bDirty = RC.m_ViewMatInverse_bDirty;
	m_ViewProjMat_bDirty = RC.m_ViewProjMat_bDirty;
	m_ViewFrustum_bDirty = RC.m_ViewFrustum_bDirty;

	m_bFork = true;
}

// ----------------------------------------------------------------
// Function:	~FRenderContext
// Description: N/A
// ----------------------------------------------------------------
FRenderContext::~FRenderContext()
{
	if (!m_bFork)
		delete m_pSharedData;
}

// ----------------------------------------------------------------
// Function:	Create
// Description: N/A
// ----------------------------------------------------------------
void FRenderContext::Create(FGpuContext* pGpuContext, int SysMem, int VertexBufferMem, int IndexBufferMem, int ConstantBufferMem, void* pUserData)
{
	F_ASSERT(m_pSharedData == nullptr);

  	m_pSharedData = new FRenderContextSharedData;
	m_pSharedData->m_pUserData = pUserData;
	m_pSharedData->m_BufferAllocator.Reset(new UGpuBufferAllocator(pGpuContext, VertexBufferMem, IndexBufferMem, ConstantBufferMem));
	m_pSharedData->m_Allocator.Create(SysMem, 16);
}

// ----------------------------------------------------------------
// Function:	Clear
// Description: N/A
// ----------------------------------------------------------------
void FRenderContext::Clear()
{
	m_ViewMatStack.Clear();
	m_ViewportStack.Clear();
	m_ViewFrustum_bDirty = true;
	m_ViewProjMat_bDirty = true;
	m_ViewMatInverse_bDirty = true;
	m_IncrementalPriority = 1;

	if (!m_bFork && m_pSharedData)
	{
		m_pSharedData->m_Allocator.Rewind();
		m_pSharedData->m_BufferAllocator->Clear();

		for (int i = 0; i < F_RENDERCONTEXT_MAX_PASSES; i++)
			m_pSharedData->m_aPasses[i].Clear();
	}
}

// ----------------------------------------------------------------
// Function:	DeclarePass
// Description: N/A
// ----------------------------------------------------------------
void FRenderContext::DeclarePass(int iPass, const char* pName, int nMaxCommands, bool bSort)
{
	F_ASSERT(!m_bFork);
	F_ASSERT(iPass >= 0 && iPass < F_RENDERCONTEXT_MAX_PASSES);

	m_pSharedData->m_aPasses[iPass].Declare(pName, nMaxCommands, bSort);
}

// ----------------------------------------------------------------
// Function:	SubmitPass
// Description: N/A
// ----------------------------------------------------------------
void FRenderContext::SubmitPass(int iPass, FGpuContext* pGpuContext)
{
	F_ASSERT(!m_bFork);
	F_ASSERT(iPass >= 0 && iPass < F_RENDERCONTEXT_MAX_PASSES);

	m_pSharedData->m_aPasses[iPass].Submit(this, nullptr, pGpuContext);
}

// ----------------------------------------------------------------
// Function:	SubmitPass
// Description: N/A
// ----------------------------------------------------------------
void FRenderContext::SubmitPass(int iPass, FGpuThread& rGpuThread, FGpuContext* pGpuContext)
{
	F_ASSERT(!m_bFork);
	F_ASSERT(iPass >= 0 && iPass < F_RENDERCONTEXT_MAX_PASSES);

	m_pSharedData->m_aPasses[iPass].Submit(this, &rGpuThread, pGpuContext);
}

// ----------------------------------------------------------------
// Function:	IsEmptyPass
// Description: N/A
// ----------------------------------------------------------------
bool FRenderContext::IsEmptyPass(int iPass) const
{
	F_ASSERT(iPass >= 0 && iPass < F_RENDERCONTEXT_MAX_PASSES);

	const FRenderPassContext& Pass = m_pSharedData->m_aPasses[iPass];

	return !Pass.IsCreated() || Pass.IsEmpty();
}

// ----------------------------------------------------------------
// Function:	Add
// Description: N/A
// ----------------------------------------------------------------
void FRenderContext::Add(int iPass, FGpuCommand* pCommand)
{
	F_ASSERT(iPass >= 0 && iPass < F_RENDERCONTEXT_MAX_PASSES);

	if (m_ViewportStack.IsNonEmpty())
	{
		const FViewport* pViewport = GetViewport();

		const ivec2& ViewportPos = pViewport->GetPosition();
		const ivec2& ViewportDim = pViewport->GetDimensions();

		pCommand->m_ViewportX = ViewportPos.x;
		pCommand->m_ViewportY = ViewportPos.y;
		pCommand->m_ViewportW = ViewportDim.x;
		pCommand->m_ViewportH = ViewportDim.y;
		pCommand->m_ViewportOriginTopLeft = pViewport->GetOrigin() == FViewport::ORIGIN_TOPLEFT ? 1 : 0;
	}
	else
		pCommand->m_Viewport = 0;

	m_pSharedData->m_aPasses[iPass].Add(&m_pSharedData->m_Allocator, pCommand);
}

// ----------------------------------------------------------------
// Function:	AddClear
// Description: N/A
// ----------------------------------------------------------------
void FRenderContext::AddClear(int iPass, int32 Priority, int ClearFlags, const FColor128f& Color, fp32 Depth, uint8 Stencil)
{
	FGpuCommand_Clear* pCommand = Alloc<FGpuCommand_Clear>();
	pCommand->SetPriority(Priority);
	pCommand->m_Color = Color;
	pCommand->m_Depth = Depth;
	pCommand->m_Stencil = Stencil;
	pCommand->m_ClearFlags = uint8(ClearFlags);

	Add(iPass, pCommand);
}

// ----------------------------------------------------------------
// Function:	AddGeometry
// Description: N/A
// ----------------------------------------------------------------
void FRenderContext::AddGeometry(int iPass, int32 Priority, FGpuAttrib* pAttrib, const FGpuGeometry* pGeometry)
{
	FGpuCommand_Geometry* pCommand = Alloc<FGpuCommand_Geometry>();
	pCommand->SetAttrib(pAttrib);
	pCommand->SetPriority(Priority);
	pCommand->SetGeometry(pGeometry);

	Add(iPass, pCommand);
}

// ----------------------------------------------------------------
// Function:	AddFramebuffer
// Description: N/A
// ----------------------------------------------------------------
void FRenderContext::AddFramebuffer(int iPass, int32 Priority, const FGpuFramebuffer* pFramebuffer, int iMipLevel)
{
	FGpuCommand_Framebuffer* pCommand = Alloc<FGpuCommand_Framebuffer>();
	pCommand->SetPriority(Priority);
	pCommand->SetFramebuffer(pFramebuffer);
	pCommand->m_ColorAttachmentMipLevel = uint8(iMipLevel);

	Add(iPass, pCommand);
}

// ----------------------------------------------------------------
// Function:	AddPageFlip
// Description: N/A
// ----------------------------------------------------------------
void FRenderContext::AddPageFlip(int iPass, int32 Priority)
{
	FGpuCommand_PageFlip* pCommand = Alloc<FGpuCommand_PageFlip>();
	pCommand->SetPriority(Priority);

	Add(iPass, pCommand);
}

// ----------------------------------------------------------------
// Function:	PushViewTransform
// Description: N/A
// ----------------------------------------------------------------
void FRenderContext::PushViewTransform(const mat4& ViewMat)
{
	m_ViewMatStack.PushBack(ViewMat);
	m_ViewMatInverse_bDirty = true;
	m_ViewProjMat_bDirty = true;
	m_ViewFrustum_bDirty = true;
}

// ----------------------------------------------------------------
// Function:	PopViewTransform
// Description: N/A
// ----------------------------------------------------------------
void FRenderContext::PopViewTransform()
{
	m_ViewMatStack.PopBack();
	m_ViewMatInverse_bDirty = true;
	m_ViewProjMat_bDirty = true;
	m_ViewFrustum_bDirty = true;
}

// ----------------------------------------------------------------
// Function:	GetViewPosition
// Description: N/A
// ----------------------------------------------------------------
vec3 FRenderContext::GetViewPosition()
{
	return GetViewTransformInverse().GetTranslation();
}

// ----------------------------------------------------------------
// Function:	GetViewTransform
// Description: N/A
// ----------------------------------------------------------------
const mat4& FRenderContext::GetViewTransform()
{
	return m_ViewMatStack.GetLast();
}

// ----------------------------------------------------------------
// Function:	GetViewTransformInverse
// Description: N/A
// ----------------------------------------------------------------
const mat4& FRenderContext::GetViewTransformInverse()
{
	if (m_ViewMatInverse_bDirty)
	{
		m_ViewMatInverse = GetViewTransform();
		m_ViewMatInverse.InverseOrthogonal();
		m_ViewMatInverse_bDirty = false;
	}

	return m_ViewMatInverse;
}

// ----------------------------------------------------------------
// Function:	GetViewProjectionTransform
// Description: N/A
// ----------------------------------------------------------------
const mat4& FRenderContext::GetViewProjectionTransform()
{
	if (m_ViewProjMat_bDirty)
	{
		m_ViewProjMat = GetViewport()->GetProjectionMat() * GetViewTransform();
		m_ViewProjMat_bDirty = false;
	}

	return m_ViewProjMat;
}

// ----------------------------------------------------------------
// Function:	GetViewFrustum
// Description: N/A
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
// Description: N/A
// ----------------------------------------------------------------
void FRenderContext::PushViewport(const FViewport& Viewport)
{
	m_ViewportStack.PushBack(Viewport);
	m_ViewProjMat_bDirty = true;
	m_ViewFrustum_bDirty = true;
}

// ----------------------------------------------------------------
// Function:	PushViewport
// Description: N/A
// ----------------------------------------------------------------
void FRenderContext::PushViewport(const FViewport* pViewport)
{
	PushViewport(*pViewport);
}

// ----------------------------------------------------------------
// Function:	PopViewport
// Description: N/A
// ----------------------------------------------------------------
void FRenderContext::PopViewport()
{
	m_ViewportStack.PopBack();
	m_ViewProjMat_bDirty = true;
}

// ----------------------------------------------------------------
// Function:	GetViewport
// Description: N/A
// ----------------------------------------------------------------
const FViewport* FRenderContext::GetViewport()
{
	return &m_ViewportStack.GetLast();
}

// ----------------------------------------------------------------
// Function:	Alloc
// Description: N/A
// ----------------------------------------------------------------
void* FRenderContext::Alloc(int nBytes, const void* pInitialData)
{
	void* pSysMem = m_pSharedData->m_Allocator.Alloc(nBytes);

	if (pInitialData)
		FMemory::Copy(pSysMem, pInitialData, nBytes);

	return pSysMem;
}

// ----------------------------------------------------------------
// Function:	AllocAttrib
// Description: N/A
// ----------------------------------------------------------------
FGpuAttrib* FRenderContext::AllocAttrib(const FGpuAttrib* pTemplate)
{
	if (pTemplate)
	{
		FGpuAttrib* pAttrib = (FGpuAttrib*)Alloc(sizeof(FGpuAttrib));
		return FPlacementNew(pAttrib, FGpuAttrib(*pTemplate));
	}
	else
		return Alloc<FGpuAttrib>();
}

// ----------------------------------------------------------------
// Function:	AllocBuffer
// Description: N/A
// ----------------------------------------------------------------
FGpuBuffer* FRenderContext::AllocBuffer(FGpuBufferType Type, int nBytes, const void* pData)
{
	FGpuBuffer* pBuffer = m_pSharedData->m_BufferAllocator->Alloc(this, Type, nBytes);
	pBuffer->Update(F_GPU_LOCALDATA_STATIC, pData);
	return pBuffer;
}

// ----------------------------------------------------------------
// Function:	AllocGeometry
// Description: N/A
// ----------------------------------------------------------------
FGpuGeometry* FRenderContext::AllocGeometry()
{
	return FGpuGeometry::PlacementNew(Alloc(sizeof(FGpuGeometry)));
}

// ----------------------------------------------------------------
// Function:	AllocChain
// Description: N/A
// ----------------------------------------------------------------
FGpuCommand_Chain* FRenderContext::AllocChain(uint16 nMaxCommands)
{
	FGpuCommand_Chain* pChain = Alloc<FGpuCommand_Chain>();
	pChain->m_nCommands = 0;
	pChain->m_ppCommands = (FGpuCommand**)Alloc(nMaxCommands * sizeof(FGpuCommand*));
	pChain->m_nMaxCommands = nMaxCommands;
	return pChain;
}

// ----------------------------------------------------------------
// Function:	GetNextSequentialPriority
// Description: N/A
// ----------------------------------------------------------------
int32 FRenderContext::GetNextSequentialPriority(int nIncrements)
{
	return m_IncrementalPriority.fetch_add(nIncrements);
}
