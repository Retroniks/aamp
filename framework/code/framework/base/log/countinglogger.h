// ----------------------------------------------------------------
// File: countinglogger.h
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#pragma once

#include <atomic>
#include <framework/base/log/log.h>

// ----------------------------------------------------------------
// Class:		FCountingLogger
// Description:	Counts the warnings and errors logged on any thread without filtering them
// ----------------------------------------------------------------
class FCountingLogger : public FLogger
{
public:
	// Count a warning
	virtual bool OnWarning(const char*) override { m_nWarnings++; return true; }
	// Count an error or a fatal error
	virtual bool OnError(const char*) override { m_nErrors++; return true; }

	// Return the number of warnings logged
	int GetNumWarnings() const { return m_nWarnings; }
	// Return the number of errors logged, fatal errors included
	int GetNumErrors() const { return m_nErrors; }

private:
	std::atomic<int> m_nWarnings = 0;
	std::atomic<int> m_nErrors = 0;
};
