// ----------------------------------------------------------------
// File: sys.h
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#ifndef FRAMEWORK_SYS
#define FRAMEWORK_SYS

#include "base.h"

namespace NFramework
{
	// Debug utilities
	void	Breakpoint();

	// Timer functionality
	int64	GetTickFreq();
	int64	GetTickCount();
}

#endif
