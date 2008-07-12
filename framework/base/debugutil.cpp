// ----------------------------------------------------------------
// File: debugutil.cpp
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#include <framework/base/base.h>
#include <framework/base/log.h>

#ifndef CONF_FINAL

// ----------------------------------------------------------------
// Name:		AssertMessage
// Description: None
// ----------------------------------------------------------------
void AssertMessage(const char *pStatementString, const char *pFile, int Line)
{
	NFramework::CLog::Write("%s(%d) : Assert '%s'\n", pFile, Line, pStatementString);
}

#endif
