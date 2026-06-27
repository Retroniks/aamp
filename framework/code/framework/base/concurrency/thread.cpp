// ----------------------------------------------------------------
// File: thread.cpp
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#include "thread.h"

// ----------------------------------------------------------------
// Function:	VirtualThreadEntry
// Description:	N/A
// ----------------------------------------------------------------
static void VirtualThreadEntry(FThread* pThread, void* /*pUserData*/)
{
	FCpu::Thread::DefaultInit();

	pThread->VirtualEntry();
}

// ----------------------------------------------------------------
// Function:	Create
// Description:	N/A
// ----------------------------------------------------------------
void FThread::Create(const char* pName, LPriority Priority)
{
	Create(pName, VirtualThreadEntry, nullptr, Priority);
}
