// ----------------------------------------------------------------
// File: gpu_resource_delete_queue.h
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#pragma once

#include <framework/base/container/array.h>
#include <framework/base/concurrency/mutex.h>

class FGpuResource;

// ----------------------------------------------------------------
// Class:		FGpuResourceDeleteQueue
// Description:	Manages deferred deletion of GPU resources
// ----------------------------------------------------------------
class FGpuResourceDeleteQueue
{
	struct LEntry
	{
		FGpuResource* m_pResource;
		uint64 m_SubmitId;
	};

public:
	FGpuResourceDeleteQueue() = default;
	~FGpuResourceDeleteQueue();

	// Enqueue a resource for deletion
	void Enqueue(FGpuResource* pResource, uint64 SubmitId);
	// Delete all entries whose SubmitId <= CompletedID
	void Flush(uint64 CompletedID);

private:
	FArray<LEntry> m_Queue;
	FMutex m_Mutex;
};
