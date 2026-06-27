// ----------------------------------------------------------------
// File: thread.h
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#pragma once

#include <atomic>
#include <framework/base/base.h>

// ----------------------------------------------------------------
// Class:		FThread
// Description:	N/A
// ----------------------------------------------------------------
class FThread
{
	F_DELETE_COPY_MOVE_ASSIGN(FThread);

public:
	enum class LPriority
	{
		LOW,
		NORMAL,
		HIGH,
		CRITICAL
	};

	using LThreadFunc = void (*)(FThread*, void*);

	FThread();
	virtual ~FThread();

	// Creates a new thread	running a virutal function
	void Create(const char* pName, LPriority Priority = LPriority::NORMAL);
	// Creates a new thread running a static function
	void Create(const char* pName, LThreadFunc pfnFunc, void* pUserData = nullptr, LPriority Priority = LPriority::NORMAL);
	// Waits for thread to exit
	void Wait();
	// Sets the terminate flag and optinally waits for the thread to exit
	void Terminate(bool bWait);
	// Returns true if we are terminating
	bool IsTerminating() const { return m_bTerminate; }

	// Virtual thread entry when not using a static thread function
	virtual void VirtualEntry() { F_BREAKPOINT; /* Override this function */ }

private:
	struct FThreadImpl* GetImpl() { return (FThreadImpl*)m_aImplStorage; }
	alignas(std::max_align_t) uint8 m_aImplStorage[64];

	std::atomic<bool> m_bTerminate = false;
};
