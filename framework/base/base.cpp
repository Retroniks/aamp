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
void AssertImpl(const char *pStatementString, bool StatementValue)
{
	if (StatementValue == false)
	{
		NFramework::CLog::Write("Assert '%s'\n", pStatementString);
		NFramework::Breakpoint();
	}
}

#endif
