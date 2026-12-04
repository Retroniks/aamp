// ----------------------------------------------------------------
// File: base_posix_crashhandler.cpp
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#if defined F_PLATFORM_POSIX

#include <cstdlib>
#include <execinfo.h>
#include <signal.h>
#include <unistd.h>
#include <framework/base/log/log.h>
#include <framework/base/platform/platform.h>

static constexpr int MAX_FRAMES = 32;

// ----------------------------------------------------------------
// Function:	CrashSignalHandler
// Description:	Log the callstack and re-raise the fatal signal
// ----------------------------------------------------------------
static void CrashSignalHandler(int Signal)
{
	// Returning lets the fault recur at the original instruction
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

	if (raise(Signal) != 0)
		_exit(128 + Signal);
}

// ----------------------------------------------------------------
// Function:	InstallCrashHandler
// Description:	Installs fatal signal handlers for crash reporting
// ----------------------------------------------------------------
void InstallCrashHandler()
{
	struct sigaction Action{};
	Action.sa_handler = CrashSignalHandler;
	Action.sa_flags = SA_RESETHAND;
	sigemptyset(&Action.sa_mask);

	sigaction(SIGSEGV, &Action, nullptr);
	sigaction(SIGFPE, &Action, nullptr);
	sigaction(SIGILL, &Action, nullptr);
	sigaction(SIGBUS, &Action, nullptr);
}

#endif
