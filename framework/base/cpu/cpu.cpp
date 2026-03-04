// ----------------------------------------------------------------
// File: cpu.cpp
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#include <framework/base/base.h>

// ----------------------------------------------------------------
// Function:	DefaultInit
// Description: N/A
// ----------------------------------------------------------------
void FCpu::Thread::DefaultInit()
{
	SetFlags(FLAG_FTZ);
}
