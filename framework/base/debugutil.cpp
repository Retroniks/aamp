// ----------------------------------------------------------------
// File: debugutil.cpp
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#include <framework/base/base.h>

#ifdef FW_ASSERTS

// ----------------------------------------------------------------
// Function:	AssertMessage
// Description: None
// ----------------------------------------------------------------
void AssertMessage(const char *pStatement, const char *pMessage, const char *pFile, int Line)
{
	FW_TRACE("%s(%d) : Assert '%s' failed: %s\n", pFile, Line, pStatement, pMessage);
}

#endif
