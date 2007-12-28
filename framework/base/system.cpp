// ----------------------------------------------------------------
// File: sys.cpp
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#define WIN32_LEAN_AND_MEAN
#define VC_EXTRALEAN
#include <windows.h>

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
	int64 f;
	QueryPerformanceFrequency((LARGE_INTEGER*)&f);
	return f;
}

// ----------------------------------------------------------------
// Name:		GetTickCount
// Description: None
// ----------------------------------------------------------------
int64 NFramework::GetTickCount()
{
	int64 c;
	QueryPerformanceCounter((LARGE_INTEGER*)&c);
	return c;
}
