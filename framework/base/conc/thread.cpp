// ----------------------------------------------------------------
// File: thread.cpp
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#include "thread.h"

// ----------------------------------------------------------------
// Function:	Terminate
// Description: N/A
// ----------------------------------------------------------------
void FThread::Terminate()
{
	// Flag for termination
	m_bTerminate = true;

	// And wait (if created)
	if (IsCreated())
		Wait();
}
