// ----------------------------------------------------------------
// File: platform_windows.cpp
// Note: All UNIX specific code goes here
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#ifdef PLATFORM_UNIX

#include <cstdio>
#include <framework/base/base.h>

using namespace NFramework;

// ----------------------------------------------------------------
// Name:		DebugOutput
// Description: None
// ----------------------------------------------------------------
void NFramework::DebugOutput(const char *pStr)
{
	printf(pStr);
}

#endif
