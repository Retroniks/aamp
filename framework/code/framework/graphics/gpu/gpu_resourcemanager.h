// ----------------------------------------------------------------
// File: gpu_resourcemanager.h
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#pragma once

#include <atomic>
#include <framework/base/concurrency/mutex.h>
#include <framework/base/container/array.h>
#include <framework/base/container/hashmap.h>
#include <framework/base/container/queue.h>
#include <framework/base/container/treemap.h>
#include <framework/base/time/time.h>
#include <framework/base/types/uniqueptr.h>
#include "gpu_buffer.h"
#include "gpu_texture.h"

class FGpuContext;
class FGpuNativeResource;

// ----------------------------------------------------------------
// Struct:		FGpuResourceManagerConfig
// Description:	Per-driver queued resource scheduling limits
// ----------------------------------------------------------------
struct FGpuResourceManagerConfig
{
	FDuration m_MaxAdmissionTime;
	size_t m_MaxInFlightBytes = 0;
	int m_MaxAdmissionCount = 1;
	bool m_bLogTiming = false;
};

// ----------------------------------------------------------------
// Struct:		FGpuResourceDeleteConfig
// Description:	Per-driver deferred deletion limits
// ----------------------------------------------------------------
struct FGpuResourceDeleteConfig
{
	FDuration m_MaxDeleteTime;
	int m_MaxDeleteCount = 1;
};

// ----------------------------------------------------------------
// Struct:		FGpuResourceQueueInfo
// Description:	Outstanding queued GPU resource work
// ----------------------------------------------------------------
struct FGpuResourceQueueInfo
{
	int m_ResourceCount = 0;
	size_t m_Bytes = 0;
};

// ----------------------------------------------------------------
// Class:		FGpuResourceManager
// Description:	Creates queued GPU resources at a bounded rate so that resource-loading bursts do not stall a frame
// ----------------------------------------------------------------
class FGpuResourceManager
{
	F_DELETE_COPY_MOVE_ASSIGN(FGpuResourceManager);

	class LQueuedTexture;
	class LQueuedBuffer;

	// Proxy state shared with the manager, guarded by m_Mutex
	struct LProxyState
	{
		// True while the manager owns the proxy and is responsible for destroying it
		bool m_bPending = true;
		// True when the owner released the proxy before it became resident
		bool m_bReleased = false;
	};

	// Resource waiting to be created
	struct LJob
	{
		FGpuResource* m_pResource = nullptr;
		LProxyState* m_pState = nullptr;
		FGpuTextureDesc m_TextureDesc;
		FGpuBufferDesc m_BufferDesc;
		size_t m_PayloadBytes = 0;
		bool m_bTexture = false;
	};

	struct LInFlight
	{
		FGpuResource* m_pResource = nullptr;
		LProxyState* m_pState = nullptr;
		size_t m_PayloadBytes = 0;
		bool m_bTexture = false;
	};

	// Deferred deletion state, guarded by a separate mutex
	class LDeleteQueue
	{
	public:
		~LDeleteQueue();
		void Enqueue(FGpuResource* pResource, uint64 SubmitId);
		void Flush(uint64 CompletedId, const FGpuResourceDeleteConfig& Config);
		void Drain();

	private:
		FMutex m_Mutex;
		FTreeMap<uint64, FArray<FGpuResource*>> m_Queue;
		FArray<FGpuResource*> m_Ready;
	};

	// Why admission stopped during the last processed frame, for timing diagnostics
	enum class LAdmissionLimit
	{
		NONE,
		EMPTY,
		COUNT,
		TIME,
		IN_FLIGHT_BYTES,
	};

public:
	FGpuResourceManager(FGpuContext* pContext, const FGpuResourceManagerConfig& Config);
	~FGpuResourceManager();

	// Returns a texture that samples as the placeholder until it becomes resident
	FGpuTexture* CreateTexture(const FGpuTextureDesc&);
	// Returns a buffer that is not resident until it is created
	FGpuBuffer* CreateBuffer(const FGpuBufferDesc&);
	// Creates queued resources within the remaining frame budget (GPU thread only)
	void Process();
	// Starts a new frame budget (GPU thread only)
	void ResetFrameBudget();
	// Wait for and release queued work before the transfer manager is destroyed
	void DrainInitialResources();

	// Enqueue a resource for deletion after a submission completes
	void EnqueueDelete(FGpuResource* pResource, uint64 SubmitId);
	// Delete eligible resources within the configured frame budget
	void FlushDeleteQueue(uint64 CompletedId, const FGpuResourceDeleteConfig& Config);
	// Delete every enqueued resource after the GPU is idle
	void DrainDeleteQueue();

	// Returns an approximate unlocked snapshot of queued and uploading resources, for diagnostics only
	FGpuResourceQueueInfo GetQueueInfo() const;

	// Returns true when a texture with this descriptor supports queued creation
	static bool CanQueue(const FGpuTextureDesc&);
	// Returns true when a buffer with this descriptor supports queued creation
	static bool CanQueue(const FGpuBufferDesc&);

private:
	// Append a new resource job while holding the queue mutex
	void Enqueue(LJob&& Job);
	// Take the next fitting job and discard jobs released before creation
	bool Dequeue(LJob& rJob, size_t MaxPayloadBytes, bool bAllowOversized);
	// Create a native resource and stage the initial transfer
	void Create(LJob& rJob);
	// Create a native resource without recursively queueing it
	FGpuNativeResource* CreateNative(const LJob& Job);
	// Publish a completed native resource to the proxy
	bool Publish(const LInFlight& InFlight, FGpuNativeResource* pNative);
	// Complete a resource whose initial transfer finished
	void Complete(FGpuNativeResource* pNative);
	// Poll transfer completion and publish completed resources
	void PollCompleted();

	// Create every placeholder up front so one is never created while a command buffer is being recorded
	void CreatePlaceholderTextures();
	// Return a type-compatible placeholder texture until the resource becomes resident
	FGpuTexture* GetPlaceholderTexture(FGpuTextureType Type);
	// Destroy all placeholder textures during manager teardown
	void DestroyPlaceholderTextures();

	// Mark a released proxy and report whether the manager owns the destruction
	bool DeferRelease(LProxyState& rState);

	// Release copied resource data held by a queued job
	static void FreePayload(LJob& rJob);

private:
	FGpuContext* m_pContext;
	FUniquePtr<FGpuTexture> m_aPlaceholderTextures[F_GPU_TEXTURE_CUBE + 1];

	// Queued resource creation
	FMutex m_Mutex;
	FQueue<LJob> m_Jobs;
	FHashMap<FGpuNativeResource*, LInFlight> m_InFlight;

	// Deferred resource deletion
	LDeleteQueue m_DeleteQueue;

	// Scheduling
	FGpuResourceManagerConfig m_Config;
	FDuration m_FrameAdmissionTime;
	LAdmissionLimit m_AdmissionLimit = LAdmissionLimit::NONE;

	// Diagnostics
	std::atomic<size_t> m_InFlightBytes = 0;
	std::atomic<int> m_QueuedResourceCount = 0;
	std::atomic<size_t> m_QueuedBytes = 0;
	std::atomic<int> m_InFlightResourceCount = 0;

	// Frame state
	int m_nFrameAdmissionCount = 0;
	bool m_bFrameBoundarySeen = false;
};
