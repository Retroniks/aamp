// ----------------------------------------------------------------
// File: gpu_thread.h
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#pragma once

#include <framework/base/container/ringbuffer.h>
#include <framework/base/concurrency/mutex.h>
#include <framework/base/concurrency/thread.h>

class FGpuContext;
class FGpuCommandBufferDesc;

// ----------------------------------------------------------------
// Class:		FGpuThread
// Description: N/A
// ----------------------------------------------------------------
class FGpuThread : private FThread
{
	struct LSubmitInfo
	{
		FGpuContext* m_pContext;
		const FGpuCommandBufferDesc* m_pCommandBufferDesc;
	};

public:
	FGpuThread();
	~FGpuThread();

	// Create thread
	void Create();
	// Submit a command buffer for rendering
	void Submit(FGpuContext*, const FGpuCommandBufferDesc*);
	// Reloads all loaded programs
	void ReloadPrograms(FGpuContext*);
	// Wait for all submitted commands
	void Wait();
	// Wait and terminate
	void Terminate();

	// Thread entry
	virtual void VirtualEntry() override;

private:
	FRingBufferInplace<LSubmitInfo, 128> m_Queue;
	FCondition m_QueueEmpty;
	FCondition m_QueueNotEmpty;
	FMutex m_QueueMutex;
	bool m_bQueueEmpty = false;
	std::atomic<bool> m_bReloadPrograms = false;
};
