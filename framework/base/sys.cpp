// ----------------------------------------------------------------
// File: sys.cpp
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#include "sys.h"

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
