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
// Name:		AssertImpl
// Description: None
// ----------------------------------------------------------------
void AssertImpl(bool Statement, const char *pStatementString, const char *pFile, int Line)
{
	if (Statement == false)
	{
		NFramework::CLog::Write("%s(%d) : Assert '%s'\n", pFile, Line, pStatementString);
		NFramework::Breakpoint();
	}
}

#endif
