// ----------------------------------------------------------------
// File: thread.h
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#pragma once

#include <framework/base/base.h>
#include <framework/base/concurrency/atomic.h>

// ----------------------------------------------------------------
// Class:		FThread
// Description: N/A
// ----------------------------------------------------------------
class FThread
{
	F_DISALLOW_COPY_AND_ASSIGN(FThread);

public:
	typedef void (*LThreadFunc)(FThread*, void*);

	FThread();
	~FThread();

	// Creates a new thread
	void Create(const char* pName, LThreadFunc pfnFunc, void* pUserData = nullptr);
	// Waits for thread to exit
	void Wait();
	// Sets the terminate flag and calls Wait
	void Terminate();
	// Returns true if we are terminating
	bool IsTerminating() const { return m_bTerminate; }

private:
	struct FThreadImpl* GetImpl() { return (FThreadImpl*)m_ImplData; }
	uint8 m_ImplData[64];

	FAtomicFlag m_bTerminate;
};
