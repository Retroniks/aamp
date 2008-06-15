// ----------------------------------------------------------------
// File: base.cpp
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#include "base.h"
#include "system.h"
#include "log.h"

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
