// ----------------------------------------------------------------
// File: base_posix_crashhandler.cpp
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#if defined F_PLATFORM_POSIX

#include <cstdlib>
#include <execinfo.h>
#include <sys/signal.h>
#include <framework/base/log/log.h>
#include <framework/base/platform/platform.h>

static constexpr int MAX_FRAMES = 32;

// ----------------------------------------------------------------
// Function:	CrashSignalHandler
// Description:	Prints the callstack and aborts on fatal signals
// ----------------------------------------------------------------
static void CrashSignalHandler(int Signal)
{
	// Reset to default handler to avoid recursion if abort() re-raises
	signal(Signal, SIG_DFL);

	// Returning re-raises against the default handler just restored, leaving the signal to the debugger
	if (FPlatform::IsDebuggerPresent())
		return;

	const char* pSignalName = nullptr;
	switch (Signal)
	{
		case SIGSEGV:
			pSignalName = "SIGSEGV";
			break;
		case SIGABRT:
			pSignalName = "SIGABRT";
			break;
		case SIGFPE:
			pSignalName = "SIGFPE";
			break;
		case SIGILL:
			pSignalName = "SIGILL";
			break;
		case SIGBUS:
			pSignalName = "SIGBUS";
			break;
		default:
			pSignalName = "UNKNOWN";
			break;
	}

	FLog::Print("[CrashHandler] Signal %s (%d) - callstack:\n", pSignalName, Signal);

	void* aFrames[MAX_FRAMES];
	const int nFrames = backtrace(aFrames, MAX_FRAMES);
	char** ppSymbols = backtrace_symbols(aFrames, nFrames);

	for (int i = 0; i < nFrames; i++)
		FLog::Print("  %2d: %s\n", i, ppSymbols ? ppSymbols[i] : "???");

	std::free(ppSymbols);

	FLog::Error("[CrashHandler] Signal %s (%d) - aborting", pSignalName, Signal);

	std::abort();
}

// ----------------------------------------------------------------
// Function:	InstallCrashHandler
// Description:	Installs fatal signal handlers for crash reporting
// ----------------------------------------------------------------
void InstallCrashHandler()
{
	signal(SIGSEGV, CrashSignalHandler);
	signal(SIGFPE, CrashSignalHandler);
	signal(SIGILL, CrashSignalHandler);
	signal(SIGBUS, CrashSignalHandler);
}

#endif
