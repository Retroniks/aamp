// ----------------------------------------------------------------
// File: sys.cpp
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#include "system.h"

// ----------------------------------------------------------------
// Name:		Breakpoint
// Description: Breaks in to the debugger
// ----------------------------------------------------------------
void NFramework::Breakpoint()
{
#if defined(COMPILER_CL)
	__asm int 0x3
#elif defined(COMPILER_GCC)

#endif
}

// ----------------------------------------------------------------
// Name:		GetTickFreq
// Description: None
// ----------------------------------------------------------------
int64 NFramework::GetTickFreq()
{
	return 0;
}

// ----------------------------------------------------------------
// Name:		GetTickCount
// Description: None
// ----------------------------------------------------------------
int64 NFramework::GetTickCount()
{
	return 0;
}
