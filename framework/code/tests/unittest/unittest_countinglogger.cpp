// ----------------------------------------------------------------
// File: unittest_countinglogger.cpp
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#include <framework/base/concurrency/thread.h>
#include <framework/base/log/countinglogger.h>
#include "unittest.h"

// ----------------------------------------------------------------
// Struct:		LSilentLogger
// Description:	Filters out every message so the test prints nothing and counts the warnings and errors that reach it
// ----------------------------------------------------------------
struct LSilentLogger : public FLogger
{
	virtual bool OnPrint(const char*) override { return false; }
	virtual bool OnInfo(const char*) override { return false; }
	virtual bool OnWarning(const char*) override { m_nReceived++; return false; }
	virtual bool OnError(const char*) override { m_nReceived++; return false; }

	std::atomic<int> m_nReceived = 0;
};

// ----------------------------------------------------------------
// Function:	LogFromThread
// Description:	N/A
// ----------------------------------------------------------------
static void LogFromThread(FThread*, void*)
{
	FLog::Warning("Warning from another thread");
	FLog::Error("Error from another thread");
}

// ----------------------------------------------------------------
// Function:	FUnitTest_FCountingLogger_Count
// Description:	N/A
// ----------------------------------------------------------------
static int FUnitTest_FCountingLogger_Count()
{
	LSilentLogger Silent;
	FCountingLogger Counter;
	{
		// The logger added last sees a message first, so the counter sees every message before the silent logger filters it
		FScopeLogger SilentScope(&Silent);
		FScopeLogger CounterScope(&Counter);

		FLog::Print("Print is not counted\n");
		FLog::Info("Info is not counted");
		FLog::Warning("Warning");
		FLog::Error("Error");

		FThread Thread;
		Thread.Create("CountingLoggerTest", LogFromThread);
		Thread.Wait();
	}

	if (Counter.GetNumWarnings() != 2)
		return __LINE__;
	if (Counter.GetNumErrors() != 2)
		return __LINE__;

	// The counter does not filter, so every warning and error also reached the logger added before it
	if (Silent.m_nReceived != 4)
		return __LINE__;

	return 0;
}
F_UNITTEST_REGISTER("FCountingLogger", "Count", FUnitTest_FCountingLogger_Count);
