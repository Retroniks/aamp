// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// File: debug.cpp
//
// Copyright (C) Markus Buretorp
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

#ifdef F_ENABLE_ASSERT

#include <framework/base/base.h>

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	FAssertHandler
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void FAssertHandler(const char* pStatement, const char* pMessage, const char* pFile, const char* pFunc, int Line)
{
	if (pMessage == nullptr)
		pMessage = "No message";

	FTraceMessage("%s(%d) : Assertion '%s' failed in '%s' with message '%s'\n", pFile, Line, pStatement, pFunc, pMessage);
}

#endif
