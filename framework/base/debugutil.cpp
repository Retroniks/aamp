// ----------------------------------------------------------------
// File: debugutil.cpp
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#include <framework/base/base.h>
#include <framework/base/log.h>

#ifdef FW_ASSERTS

// ----------------------------------------------------------------
// Name:		AssertMessage
// Description: None
// ----------------------------------------------------------------
void AssertMessage(const char *pStatement, const char *pMessage, const char *pFile, int Line)
{
	NFramework::CLog::Write("%s(%d) : Assert '%s' failed: %s\n", pFile, Line, pStatement, pMessage);
}

#endif
