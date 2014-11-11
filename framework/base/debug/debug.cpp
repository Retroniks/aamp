// ----------------------------------------------------------------
// File: debug.cpp
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#include <framework/base/base.h>
#include <framework/base/sys/sys.h>

// ----------------------------------------------------------------
// Function:	FAssertDebuggerPresent
// Description: N/A
// ----------------------------------------------------------------
bool FAssertDebuggerPresent()
{
	return FSystem::IsDebuggerPresent();
}

// ----------------------------------------------------------------
// Function:	FAssertHandler
// Description: N/A
// ----------------------------------------------------------------
void FAssertHandler(const char* pStatement, const char* pMessage, const char* pFile, const char* pFunc, int Line)
{
	if (pMessage == nullptr)
		pMessage = "No message";

	FLog::Warning("%s(%d) : Assertion '%s' failed in '%s' with message '%s'\n", pFile, Line, pStatement, pFunc, pMessage);
}
