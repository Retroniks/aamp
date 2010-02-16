// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// File: debugutil.cpp
//
// Copyright (C) Markus Buretorp
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

#include <framework/base/base.h>

using namespace NFramework;

#ifdef F_ENABLE_ASSERT

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	AssertMessage
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void AssertMessage(const char *pStatement, const char *pMessage, const char *pFile, const char *pFunc, int Line)
{
	if (pMessage == 0x0)
		pMessage = "No message";

	Sys_TraceMsg("%s(%d) : Assertion '%s' failed in '%s' with message '%s'\n", pFile, Line, pStatement, pFunc, pMessage);
}

#endif
