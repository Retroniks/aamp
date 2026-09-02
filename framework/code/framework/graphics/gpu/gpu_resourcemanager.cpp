// ----------------------------------------------------------------
// File: gpu_resourcemanager.cpp
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#include <atomic>
#include <framework/base/memory/memory.h>
#include <framework/base/time/timer.h>
#include "gpu_context.h"
#include "gpu_resourcemanager.h"

// ----------------------------------------------------------------
// Class:		FGpuResourceManager::LQueuedTexture
// Description:	Texture that samples as the placeholder until the manager creates it
// ----------------------------------------------------------------
class FGpuResourceManager::LQueuedTexture : public FGpuTexture
{
	friend class FGpuResourceManager;

public:
	LQueuedTexture(FGpuResourceManager* pManager, const FGpuTextureDesc& Desc) : FGpuTexture(Desc), m_pManager(pManager) { }

	virtual void Release() override;
	virtual bool IsResident() const override { return m_pNative.load(std::memory_order_acquire) != nullptr; }

protected:
	virtual FGpuTexture* ResolveTexture() override;

private:
	FGpuResourceManager* m_pManager;
	std::atomic<FGpuTexture*> m_pNative = nullptr;
	LProxyState m_State;
};

// ----------------------------------------------------------------
// Class:		FGpuResourceManager::LQueuedBuffer
// Description:	Buffer that is not resident until the manager creates it
// ----------------------------------------------------------------
class FGpuResourceManager::LQueuedBuffer : public FGpuBuffer
{
	friend class FGpuResourceManager;

public:
	LQueuedBuffer(FGpuResourceManager* pManager, const FGpuBufferDesc& Desc) : FGpuBuffer(Desc), m_pManager(pManager) { }

	virtual void Release() override;
	virtual bool IsResident() const override { return m_pNative.load(std::memory_order_acquire) != nullptr; }

protected:
	virtual FGpuBuffer* ResolveBuffer() override { return m_pNative.load(std::memory_order_acquire); }

private:
	FGpuResourceManager* m_pManager;
	std::atomic<FGpuBuffer*> m_pNative = nullptr;
	LProxyState m_State;
};

// ----------------------------------------------------------------
// Function:	Release
// Description:	N/A
// ----------------------------------------------------------------
void FGpuResourceManager::LQueuedTexture::Release()
{
	// The manager destroys this once it is done with the pending job
	if (m_pManager->DeferRelease(m_State))
		return;

	FGpuTexture* pNative = m_pNative.load(std::memory_order_acquire);
	if (pNative != nullptr)
		pNative->Release();

	FGpuResource::Destroy(this);
}

// ----------------------------------------------------------------
// Function:	ResolveTexture
// Description:	N/A
// ----------------------------------------------------------------
FGpuTexture* FGpuResourceManager::LQueuedTexture::ResolveTexture()
{
	FGpuTexture* pNative = m_pNative.load(std::memory_order_acquire);

	return pNative != nullptr ? pNative : m_pManager->GetPlaceholderTexture(GetType());
}

// ----------------------------------------------------------------
// Function:	Release
// Description:	N/A
// ----------------------------------------------------------------
void FGpuResourceManager::LQueuedBuffer::Release()
{
	// The manager destroys this once it is done with the pending job
	if (m_pManager->DeferRelease(m_State))
		return;

	FGpuBuffer* pNative = m_pNative.load(std::memory_order_acquire);
	if (pNative != nullptr)
		pNative->Release();

	FGpuResource::Destroy(this);
}

// ----------------------------------------------------------------
// Function:	~LDeleteQueue
// Description:	N/A
// ----------------------------------------------------------------
FGpuResourceManager::LDeleteQueue::~LDeleteQueue()
{
	F_ASSERT_MSG(m_Queue.IsEmpty() && m_Ready.IsEmpty(), "GPU resource leak");
}

// ----------------------------------------------------------------
// Function:	Enqueue
// Description:	N/A
// ----------------------------------------------------------------
void FGpuResourceManager::LDeleteQueue::Enqueue(FGpuResource* pResource, uint64 SubmitId)
{
	LEntry Entry;
	Entry.m_pResource = pResource;
	Entry.m_SubmitId = SubmitId;
	FCriticalSectionScope<FMutex> Lock(m_Mutex);
	int iInsert = m_Queue.GetNum();
	while (iInsert > m_iFirstPending && m_Queue[iInsert - 1].m_SubmitId > SubmitId)
		iInsert--;
	m_Queue.InsertAt(iInsert, FMove(Entry));
}

// ----------------------------------------------------------------
// Function:	Flush
// Description:	Destroy completed resources within a frame budget
// ----------------------------------------------------------------
void FGpuResourceManager::LDeleteQueue::Flush(uint64 CompletedId, const FGpuResourceDeleteConfig& Config)
{
	F_ASSERT(Config.m_MaxDeleteCount > 0);
	F_ASSERT(Config.m_MaxDeleteTime > FDuration());

	FTimer Timer;
	Timer.Start();
	FArray<FGpuResource*> Ready;
	{
		FCriticalSectionScope<FMutex> Lock(m_Mutex);
		Ready = FMove(m_Ready);

		while (Ready.GetNum() < Config.m_MaxDeleteCount && m_iFirstPending < m_Queue.GetNum())
		{
			if (Ready.IsNonEmpty() && Timer.GetElapsed() >= Config.m_MaxDeleteTime)
				break;

			const LEntry& Entry = m_Queue[m_iFirstPending];
			if (CompletedId < Entry.m_SubmitId)
				break;

			Ready.PushBack(Entry.m_pResource);
			m_iFirstPending++;
		}
		CompactLocked(Config.m_MaxDeleteCount);
	}

	int iResource = 0;
	for (; iResource < Ready.GetNum(); iResource++)
	{
		// Releasing the lock before destruction allows cascading
		if (iResource > 0 && Timer.GetElapsed() >= Config.m_MaxDeleteTime)
			break;

		FGpuResource::Destroy(Ready[iResource]);
	}

	if (iResource < Ready.GetNum())
	{
		FCriticalSectionScope<FMutex> Lock(m_Mutex);
		for (; iResource < Ready.GetNum(); iResource++)
			m_Ready.PushBack(Ready[iResource]);
	}
}

// ----------------------------------------------------------------
// Function:	Drain
// Description:	Destroy all resources after the GPU is idle
// ----------------------------------------------------------------
void FGpuResourceManager::LDeleteQueue::Drain()
{
	while (true)
	{
		FArray<FGpuResource*> Ready;
		{
			FCriticalSectionScope<FMutex> Lock(m_Mutex);
			Ready = FMove(m_Ready);
			for (int iEntry = m_iFirstPending; iEntry < m_Queue.GetNum(); iEntry++)
				Ready.PushBack(m_Queue[iEntry].m_pResource);
			m_Queue.Clear();
			m_iFirstPending = 0;
		}

		if (Ready.IsEmpty())
			return;

		for (FGpuResource* pResource : Ready)
			FGpuResource::Destroy(pResource);
	}
}

// ----------------------------------------------------------------
// Function:	CompactLocked
// Description:	Drop consumed entries without retaining a load burst's capacity
// ----------------------------------------------------------------
void FGpuResourceManager::LDeleteQueue::CompactLocked(int CompactCount)
{
	if (m_iFirstPending < CompactCount)
		return;

	const int nRemaining = m_Queue.GetNum() - m_iFirstPending;
	FArray<LEntry> Pending;
	Pending.Reserve(nRemaining + CompactCount);
	for (int iEntry = 0; iEntry < nRemaining; iEntry++)
		Pending.PushBack(FMove(m_Queue[m_iFirstPending + iEntry]));

	m_Queue = FMove(Pending);
	m_iFirstPending = 0;
}

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

// ----------------------------------------------------------------
// Function:	FGpuResourceManager
// Description:	N/A
// ----------------------------------------------------------------
FGpuResourceManager::FGpuResourceManager(FGpuContext* pContext, const FGpuResourceManagerConfig& Config) : m_pContext(pContext), m_Config(Config)
{
	F_ASSERT(pContext != nullptr);
	F_ASSERT(Config.m_MaxAdmissionCount > 0);
	F_ASSERT(Config.m_MaxAdmissionTime > FDuration());
	F_ASSERT(Config.m_MaxInFlightBytes > 0);
	F_ASSERT(Config.m_QueueCompactCount > 0);
}

// ----------------------------------------------------------------
// Function:	~FGpuResourceManager
// Description:	N/A
// ----------------------------------------------------------------
FGpuResourceManager::~FGpuResourceManager()
{
	DrainInitialResources();
	DrainDeleteQueue();
	DestroyPlaceholderTextures();

	for (int iJob = m_iNextJob; iJob < m_Jobs.GetNum(); iJob++)
	{
		FreePayload(m_Jobs[iJob]);
		FGpuResource::Destroy(m_Jobs[iJob].m_pResource);
	}
}

// ----------------------------------------------------------------
// Function:	CreateTexture
// Description:	N/A
// ----------------------------------------------------------------
FGpuTexture* FGpuResourceManager::CreateTexture(const FGpuTextureDesc& Desc)
{
	F_ASSERT(Desc.Validate());
	F_ASSERT(CanQueue(Desc));

	LQueuedTexture* pTexture = new LQueuedTexture(this, Desc);

	LJob Job;
	Job.m_pResource = pTexture;
	Job.m_pState = &pTexture->m_State;
	Job.m_TextureDesc = Desc;
	Job.m_bTexture = true;

	// Own the payload until the texture is created, copying it when the caller keeps ownership
	const int Depth = Desc.m_Type == F_GPU_TEXTURE_3D ? Desc.m_Depth : 0;
	const int nMipLevels = Desc.m_Flags & F_GPU_TEXTURE_FLAG_MIPMAPS ? FGpuTexture::GetNumMipLevels(Desc.m_Width, Desc.m_Height, Depth) : 1;
	for (int iMip = 0; iMip < nMipLevels; iMip++)
	{
		if (Desc.m_aData[iMip] == nullptr)
			continue;

		const size_t MipSize = Desc.GetMipDataSize(iMip);
		Job.m_PayloadBytes += MipSize;

		if (!Desc.m_bFreeData)
		{
			uint8* pCopy = new uint8 [MipSize];
			FMemory::Copy(pCopy, Desc.m_aData[iMip], MipSize);
			Job.m_TextureDesc.m_aData[iMip] = pCopy;
		}
	}
	Job.m_TextureDesc.m_bFreeData = true;

	Enqueue(FMove(Job));

	return pTexture;
}

// ----------------------------------------------------------------
// Function:	CreateBuffer
// Description:	N/A
// ----------------------------------------------------------------
FGpuBuffer* FGpuResourceManager::CreateBuffer(const FGpuBufferDesc& Desc)
{
	F_ASSERT(CanQueue(Desc));

	LQueuedBuffer* pBuffer = new LQueuedBuffer(this, Desc);

	LJob Job;
	Job.m_pResource = pBuffer;
	Job.m_pState = &pBuffer->m_State;
	Job.m_BufferDesc = Desc;
	Job.m_PayloadBytes = Desc.m_Size;

	// Own the payload until the buffer is created, copying it when the caller keeps ownership
	if (!Desc.m_bFreeData)
	{
		uint8* pCopy = new uint8 [Desc.m_Size];
		FMemory::Copy(pCopy, Desc.m_pData, Desc.m_Size);
		Job.m_BufferDesc.m_pData = pCopy;
	}
	Job.m_BufferDesc.m_bFreeData = true;

	Enqueue(FMove(Job));

	return pBuffer;
}

// ----------------------------------------------------------------
// Function:	Process
// Description:	N/A
// ----------------------------------------------------------------
void FGpuResourceManager::Process()
{
	PollCompleted();

	// Queued textures resolve to a placeholder, so every placeholder has to exist and be uploaded before any of them is bound
	CreatePlaceholderTextures();

	// A context that never signals a frame boundary has nothing to refresh the budget, so treat every dispatch as a frame
	if (!m_bFrameBoundarySeen)
	{
		m_nFrameAdmissionCount = 0;
		m_FrameAdmissionTime = FDuration();
	}

	m_AdmissionLimit = LAdmissionLimit::NONE;

	while (m_nFrameAdmissionCount < m_Config.m_MaxAdmissionCount)
	{
		if (m_nFrameAdmissionCount > 0 && m_FrameAdmissionTime >= m_Config.m_MaxAdmissionTime)
		{
			m_AdmissionLimit = LAdmissionLimit::TIME;
			break;
		}

		const size_t InFlightBytes = m_InFlightBytes.load(std::memory_order_relaxed);
		const size_t RemainingBytes = m_Config.m_MaxInFlightBytes - FMin(InFlightBytes, m_Config.m_MaxInFlightBytes);

		// An oversized resource is admitted by itself so FIFO work cannot deadlock indefinitely
		LJob Job;
		if (!Dequeue(Job, RemainingBytes, InFlightBytes == 0))
		{
			m_AdmissionLimit = RemainingBytes == 0 ? LAdmissionLimit::IN_FLIGHT_BYTES : LAdmissionLimit::EMPTY;
			break;
		}

		FTimer Timer;
		Timer.Start();

		Create(Job);

		m_nFrameAdmissionCount++;
		m_FrameAdmissionTime += Timer.Stop();
	}

	if (m_nFrameAdmissionCount == m_Config.m_MaxAdmissionCount)
		m_AdmissionLimit = LAdmissionLimit::COUNT;

	m_pContext->GetTransferManager()->SubmitInitialResources();
}

// ----------------------------------------------------------------
// Function:	ResetFrameBudget
// Description:	N/A
// ----------------------------------------------------------------
void FGpuResourceManager::ResetFrameBudget()
{
	if (m_Config.m_bLogTiming && m_nFrameAdmissionCount > 0)
	{
		const char* pLimit = "none";
		switch (m_AdmissionLimit)
		{
			case LAdmissionLimit::EMPTY:
				pLimit = "empty";
				break;
			case LAdmissionLimit::COUNT:
				pLimit = "count";
				break;
			case LAdmissionLimit::TIME:
				pLimit = "time";
				break;
			case LAdmissionLimit::IN_FLIGHT_BYTES:
				pLimit = "inFlightBytes";
				break;
			default:
				break;
		}

		FLog::DebugInfo("[GpuResourceTiming] admitted=%d cpu=%.3fms inFlight=%zu bytes limit=%s", m_nFrameAdmissionCount, m_FrameAdmissionTime.ToSecondsF64() * 1000.0, m_InFlightBytes.load(std::memory_order_relaxed), pLimit);
	}

	m_bFrameBoundarySeen = true;
	m_nFrameAdmissionCount = 0;
	m_FrameAdmissionTime = FDuration();
	m_AdmissionLimit = LAdmissionLimit::NONE;
}

// ----------------------------------------------------------------
// Function:	DrainInitialResources
// Description:	N/A
// ----------------------------------------------------------------
void FGpuResourceManager::DrainInitialResources()
{
	if (m_pContext->GetTransferManager() != nullptr)
	{
		m_pContext->GetTransferManager()->DrainInitialResources();
		PollCompleted();
	}

	F_ASSERT(m_InFlight.IsEmpty());
	F_ASSERT(m_InFlightBytes.load(std::memory_order_relaxed) == 0);
}

// ----------------------------------------------------------------
// Function:	EnqueueDelete
// Description:	N/A
// ----------------------------------------------------------------
void FGpuResourceManager::EnqueueDelete(FGpuResource* pResource, uint64 SubmitId)
{
	m_DeleteQueue.Enqueue(pResource, SubmitId);
}

// ----------------------------------------------------------------
// Function:	FlushDeleteQueue
// Description:	N/A
// ----------------------------------------------------------------
void FGpuResourceManager::FlushDeleteQueue(uint64 CompletedId, const FGpuResourceDeleteConfig& Config)
{
	m_DeleteQueue.Flush(CompletedId, Config);
}

// ----------------------------------------------------------------
// Function:	DrainDeleteQueue
// Description:	N/A
// ----------------------------------------------------------------
void FGpuResourceManager::DrainDeleteQueue()
{
	m_DeleteQueue.Drain();
}

// ----------------------------------------------------------------
// Function:	GetQueueInfo
// Description:	N/A
// ----------------------------------------------------------------
FGpuResourceQueueInfo FGpuResourceManager::GetQueueInfo() const
{
	FGpuResourceQueueInfo QueueInfo;
	QueueInfo.m_ResourceCount = m_QueuedResourceCount.load(std::memory_order_relaxed) + m_InFlightResourceCount.load(std::memory_order_relaxed);
	QueueInfo.m_Bytes = m_QueuedBytes.load(std::memory_order_relaxed) + m_InFlightBytes.load(std::memory_order_relaxed);

	return QueueInfo;
}

// ----------------------------------------------------------------
// Function:	Enqueue
// Description:	N/A
// ----------------------------------------------------------------
void FGpuResourceManager::Enqueue(LJob&& Job)
{
	FCriticalSectionScope<FMutex> Lock(m_Mutex);

	m_QueuedResourceCount.fetch_add(1, std::memory_order_relaxed);
	m_QueuedBytes.fetch_add(Job.m_PayloadBytes, std::memory_order_relaxed);
	m_Jobs.PushBack(FMove(Job));
}

// ----------------------------------------------------------------
// Function:	Dequeue
// Description:	Take the next job that fits, dropping the ones whose resource was released while queued
// ----------------------------------------------------------------
bool FGpuResourceManager::Dequeue(LJob& rJob, size_t MaxPayloadBytes, bool bAllowOversized)
{
	FCriticalSectionScope<FMutex> Lock(m_Mutex);

	while (m_iNextJob < m_Jobs.GetNum())
	{
		LJob& rQueued = m_Jobs[m_iNextJob];

		// Drop the ones whose resource was released while queued
		if (rQueued.m_pState->m_bReleased)
		{
			m_iNextJob++;
			rQueued.m_pState->m_bPending = false;
			F_UNUSED const int PreviousResourceCount = m_QueuedResourceCount.fetch_sub(1, std::memory_order_relaxed);
			F_UNUSED const size_t PreviousBytes = m_QueuedBytes.fetch_sub(rQueued.m_PayloadBytes, std::memory_order_relaxed);
			F_ASSERT(PreviousResourceCount > 0);
			F_ASSERT(PreviousBytes >= rQueued.m_PayloadBytes);
			FreePayload(rQueued);
			FGpuResource::Destroy(rQueued.m_pResource);
			continue;
		}

		// Leave a job that does not fit the remaining budget queued, keeping creation order intact
		if (rQueued.m_PayloadBytes > MaxPayloadBytes && !bAllowOversized)
			return false;

		m_iNextJob++;
		rJob = FMove(rQueued);
		F_UNUSED const int PreviousResourceCount = m_QueuedResourceCount.fetch_sub(1, std::memory_order_relaxed);
		F_UNUSED const size_t PreviousBytes = m_QueuedBytes.fetch_sub(rJob.m_PayloadBytes, std::memory_order_relaxed);
		F_ASSERT(PreviousResourceCount > 0);
		F_ASSERT(PreviousBytes >= rJob.m_PayloadBytes);
		CompactLocked();

		return true;
	}

	// Reclaim the queue storage once it is drained
	m_Jobs.ClearAndDeallocate();
	m_iNextJob = 0;

	return false;
}

// ----------------------------------------------------------------
// Function:	CompactLocked
// Description:	Drop the consumed prefix so a queue that never drains does not grow without bound
// ----------------------------------------------------------------
void FGpuResourceManager::CompactLocked()
{
	if (m_iNextJob < m_Config.m_QueueCompactCount)
		return;

	// Shrinking in place would keep the capacity a load burst reserved, so move the backlog into a smaller array
	const int nRemaining = m_Jobs.GetNum() - m_iNextJob;
	FArray<LJob> Backlog;
	Backlog.Reserve(nRemaining + m_Config.m_QueueCompactCount);

	for (int iJob = 0; iJob < nRemaining; iJob++)
		Backlog.PushBack(FMove(m_Jobs[m_iNextJob + iJob]));

	m_Jobs = FMove(Backlog);
	m_iNextJob = 0;
}

// ----------------------------------------------------------------
// Function:	Create
// Description:	N/A
// ----------------------------------------------------------------
void FGpuResourceManager::Create(LJob& rJob)
{
	// Creation runs outside the mutex so that loader threads never wait on GPU work
	FGpuNativeResource* pNative = CreateNative(rJob);
	if (pNative == nullptr)
		FLog::FatalError("[GpuDrv] Queued GPU resource creation failed");

	if (rJob.m_bTexture)
		m_pContext->GetTransferManager()->QueueInitialTexture(static_cast<FGpuTexture*>(pNative));
	else
		m_pContext->GetTransferManager()->QueueInitialBuffer(static_cast<FGpuBuffer*>(pNative));

	FCriticalSectionScope<FMutex> Lock(m_Mutex);
	const int iInFlight = m_InFlight.PushBack(LInFlight{});
	LInFlight& rInFlight = m_InFlight[iInFlight];
	rInFlight.m_Job = FMove(rJob);
	rInFlight.m_pNative = pNative;
	m_InFlightResourceCount.fetch_add(1, std::memory_order_relaxed);
	m_InFlightBytes.fetch_add(rInFlight.m_Job.m_PayloadBytes, std::memory_order_relaxed);
}

// ----------------------------------------------------------------
// Function:	CreateNative
// Description:	N/A
// ----------------------------------------------------------------
FGpuNativeResource* FGpuResourceManager::CreateNative(const LJob& Job)
{
	if (Job.m_bTexture)
	{
		FGpuTextureDesc Desc = Job.m_TextureDesc;
		Desc.m_CreateMode = FGpuResourceCreateMode::IMMEDIATE;

		return m_pContext->CreateTexture(Desc);
	}

	FGpuBufferDesc Desc = Job.m_BufferDesc;
	Desc.m_CreateMode = FGpuResourceCreateMode::IMMEDIATE;

	return m_pContext->CreateBuffer(Desc);
}

// ----------------------------------------------------------------
// Function:	Publish
// Description:	Hand the created resource to its proxy, returns false when the proxy was released
// ----------------------------------------------------------------
bool FGpuResourceManager::Publish(const LJob& Job, FGpuNativeResource* pNative)
{
	FCriticalSectionScope<FMutex> Lock(m_Mutex);

	Job.m_pState->m_bPending = false;
	if (Job.m_pState->m_bReleased)
		return false;

	if (Job.m_bTexture)
		static_cast<LQueuedTexture*>(Job.m_pResource)->m_pNative.store(static_cast<FGpuTexture*>(pNative), std::memory_order_release);
	else
		static_cast<LQueuedBuffer*>(Job.m_pResource)->m_pNative.store(static_cast<FGpuBuffer*>(pNative), std::memory_order_release);

	return true;
}

// ----------------------------------------------------------------
// Function:	Complete
// Description:	Publish or release an initial resource whose transfer completed
// ----------------------------------------------------------------
void FGpuResourceManager::Complete(FGpuNativeResource* pNative)
{
	LInFlight InFlight;
	bool bFound = false;
	{
		FCriticalSectionScope<FMutex> Lock(m_Mutex);
		for (int iResource = 0; iResource < m_InFlight.GetNum(); iResource++)
		{
			if (m_InFlight[iResource].m_pNative != pNative)
				continue;

			InFlight = FMove(m_InFlight[iResource]);
			m_InFlight.RemoveAtSwap(iResource);
			F_UNUSED const size_t PreviousBytes = m_InFlightBytes.fetch_sub(InFlight.m_Job.m_PayloadBytes, std::memory_order_relaxed);
			F_UNUSED const int PreviousResourceCount = m_InFlightResourceCount.fetch_sub(1, std::memory_order_relaxed);
			F_ASSERT(PreviousBytes >= InFlight.m_Job.m_PayloadBytes);
			F_ASSERT(PreviousResourceCount > 0);
			bFound = true;
			break;
		}
	}

	if (!F_VERIFY(bFound))
		return;

	if (Publish(InFlight.m_Job, pNative))
		return;

	pNative->Release();

	FGpuResource::Destroy(InFlight.m_Job.m_pResource);
}

// ----------------------------------------------------------------
// Function:	PollCompleted
// Description:	N/A
// ----------------------------------------------------------------
void FGpuResourceManager::PollCompleted()
{
	FArray<FGpuNativeResource*> Completed;
	m_pContext->GetTransferManager()->PollCompletedInitialResources(Completed);

	for (FGpuNativeResource* pNative : Completed)
		Complete(pNative);
}

// ----------------------------------------------------------------
// Function:	DeferRelease
// Description:	Returns true when the manager took over destroying the released proxy
// ----------------------------------------------------------------
bool FGpuResourceManager::DeferRelease(LProxyState& rState)
{
	FCriticalSectionScope<FMutex> Lock(m_Mutex);

	rState.m_bReleased = true;

	return rState.m_bPending;
}

// ----------------------------------------------------------------
// Function:	CreatePlaceholderTextures
// Description:	Create every placeholder up front so one is never sampled before its upload was submitted
// ----------------------------------------------------------------
void FGpuResourceManager::CreatePlaceholderTextures()
{
	if (m_aPlaceholderTextures[F_GPU_TEXTURE_2D] != nullptr)
		return;

	// A cubemap placeholder needs all 6 faces, the other types read the first texel only
	static const uint32 aTransparentBlack[F_GPU_CUBE_FACE_COUNT] = {};

	for (int iType = F_GPU_TEXTURE_2D; iType <= F_GPU_TEXTURE_CUBE; iType++)
	{
		const FGpuTextureType Type = FGpuTextureType(iType);

		FGpuTextureDesc Desc;
		Desc.m_Type = Type;
		Desc.m_Format = F_GPU_TEXTURE_FORMAT_RGBA8;
		Desc.m_Width = 1;
		Desc.m_Height = 1;
		Desc.m_Depth = Type == F_GPU_TEXTURE_2D_ARRAY || Type == F_GPU_TEXTURE_3D ? 1 : 0;
		Desc.m_aData[0] = aTransparentBlack;

		m_aPlaceholderTextures[Type].Reset(m_pContext->CreateTexture(Desc));
	}
}

// ----------------------------------------------------------------
// Function:	GetPlaceholderTexture
// Description:	N/A
// ----------------------------------------------------------------
FGpuTexture* FGpuResourceManager::GetPlaceholderTexture(FGpuTextureType Type)
{
	F_ASSERT(Type >= F_GPU_TEXTURE_2D && Type <= F_GPU_TEXTURE_CUBE);

	// Creating one here would land in the middle of command recording, after uploads were already flushed
	FGpuTexture* pPlaceholder = m_aPlaceholderTextures[Type].GetPtr();
	F_ASSERT_MSG(pPlaceholder != nullptr, "Placeholder textures must be created before a queued resource is admitted");

	return pPlaceholder;
}

// ----------------------------------------------------------------
// Function:	DestroyPlaceholderTextures
// Description:	N/A
// ----------------------------------------------------------------
void FGpuResourceManager::DestroyPlaceholderTextures()
{
	for (FUniquePtr<FGpuTexture>& rPlaceholder : m_aPlaceholderTextures)
	{
		if (rPlaceholder != nullptr)
			FGpuResource::Destroy(rPlaceholder.Release());
	}
}

// ----------------------------------------------------------------
// Function:	FreePayload
// Description:	N/A
// ----------------------------------------------------------------
void FGpuResourceManager::FreePayload(LJob& rJob)
{
	if (rJob.m_bTexture)
	{
		for (const void*& rpData : rJob.m_TextureDesc.m_aData)
		{
			delete[] static_cast<const uint8*>(rpData);
			rpData = nullptr;
		}
		rJob.m_TextureDesc.m_bFreeData = false;
	}
	else
	{
		delete[] static_cast<const uint8*>(rJob.m_BufferDesc.m_pData);
		rJob.m_BufferDesc.m_pData = nullptr;
		rJob.m_BufferDesc.m_bFreeData = false;
	}
}

// ----------------------------------------------------------------
// Function:	CanQueue
// Description:	N/A
// ----------------------------------------------------------------
bool FGpuResourceManager::CanQueue(const FGpuTextureDesc& Desc)
{
	// Depth and integer formats are excluded because sampled placeholders would be a type mismatch
	if (Desc.m_aData[0] == nullptr)
		return false;

	if (Desc.m_Type < F_GPU_TEXTURE_2D || Desc.m_Type > F_GPU_TEXTURE_CUBE)
		return false;

	return (Desc.m_Format & F_GPU_TEXTURE_BIT_ZFMT) == 0 && !FGpuTexture::IsIntegerFormat(Desc.m_Format);
}

// ----------------------------------------------------------------
// Function:	CanQueue
// Description:	N/A
// ----------------------------------------------------------------
bool FGpuResourceManager::CanQueue(const FGpuBufferDesc& Desc)
{
	// Only initialized static geometry buffers qualify, drawing from those is gated by FGpuGeometry::IsResident
	const uint32 GeometryUsage = F_GPU_BUFFER_USAGE_VERTEX | F_GPU_BUFFER_USAGE_INDEX;
	if (Desc.m_Usage == 0 || (Desc.m_Usage & ~GeometryUsage) != 0)
		return false;

	return Desc.m_Hint == F_GPU_USAGE_STATIC && Desc.m_pData != nullptr && Desc.m_Size > 0;
}
