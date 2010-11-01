// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// File: debugutil.cpp
//
// Copyright (C) Markus Buretorp
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

#ifdef F_ENABLE_ASSERT

#include <framework/system/system.h>

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	FAssertMessage
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void FAssertMessage(const char* pStatement, const char* pMessage, const char* pFile, const char* pFunc, int Line)
{
	if (pMessage == 0x0)
		pMessage = "No message";

	FSystem::Trace("%s(%d) : Assertion '%s' failed in '%s' with message '%s'\n", pFile, Line, pStatement, pFunc, pMessage);
}

#endif
