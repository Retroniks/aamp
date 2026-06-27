// ----------------------------------------------------------------
// File: debug.cpp
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#include <framework/base/base.h>
#include <framework/base/system/system.h>

// ----------------------------------------------------------------
// Function:	ClangAnalyzerNoReturn
// Description:	N/A
// ----------------------------------------------------------------
void ClangAnalyzerNoReturn()
{
}

// ----------------------------------------------------------------
// Function:	FAssertDebuggerPresent
// Description:	N/A
// ----------------------------------------------------------------
bool FAssertDebuggerPresent()
{
	return FPlatform::IsDebuggerPresent();
}

// ----------------------------------------------------------------
// Function:	FAssertHandler
// Description:	N/A
// ----------------------------------------------------------------
void FAssertHandler(const char* pStatement, const char* pMessage, const char* pFile, const char* pFunc, int Line)
{
	if (pMessage == nullptr)
		pMessage = "";

	FLog::Warning("%s(%d) : Assertion '%s' failed in '%s' with message '%s'", pFile, Line, pStatement, pFunc, pMessage);
}
