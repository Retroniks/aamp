// ----------------------------------------------------------------
// File: base_win_platform.cpp
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#ifdef F_PLATFORM_WINDOWS

#include <cstdio>
//#include <cstdlib>
#include <framework/base/system/system.h>
#include <framework/base/container/path.h>

#include "windows_h_pre.h"
#include <Windows.h>
#include <Psapi.h>
#include <signal.h>
#include "win_cpuusage.h"
#include "windows_h_post.h"

extern void InstallCrashHandler();
static void InstallSignalCallbacks();

// ----------------------------------------------------------------
// Function:	SignalCallback_Break
// Description:	N/A
// ----------------------------------------------------------------
static void SignalCallback_Break(int)
{
	// Reset
	InstallSignalCallbacks();

	// Signal
	FSystem::GetInstance().BroadcastMessage({ FSystemMessage::BREAK, {} });
}

// ----------------------------------------------------------------
// Function:	InstallSignalCallbacks
// Description:	N/A
// ----------------------------------------------------------------
static void InstallSignalCallbacks()
{
	signal(SIGINT, SignalCallback_Break);
	signal(SIGBREAK, SignalCallback_Break);
}

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

// ----------------------------------------------------------------
// Function:	Initialize3
// Description:	N/A
// ----------------------------------------------------------------
void FPlatform::Initialize3()
{
	InstallSignalCallbacks();
	InstallCrashHandler();
}

// ----------------------------------------------------------------
// Function:	Finalize2
// Description:	N/A
// ----------------------------------------------------------------
void FPlatform::Finalize2()
{
}

// ----------------------------------------------------------------
// Function:	Trace
// Description:	N/A
// ----------------------------------------------------------------
void FPlatform::Trace(const char* pMessage)
{
	// Write to stdout
	std::fputs(pMessage, stdout);

	// Write to debug output
	OutputDebugStringA(pMessage);
}

// ----------------------------------------------------------------
// Function:	Trace
// Description:	N/A
// ----------------------------------------------------------------
void FPlatform::Trace(const char* pMessage, int Length)
{
	// Write to stdout
	std::fwrite(pMessage, 1, Length, stdout);

	// Write to debug output
	OutputDebugStringA(pMessage);
}

// ----------------------------------------------------------------
// Function:	GetProcessInfo
// Description:	N/A
// ----------------------------------------------------------------
FProcessInfo FPlatform::GetProcessInfo()
{
	FProcessInfo ProcessInfo;

	// Retrieve CPU usage
	static FCPUUsage CPUUsage;
	ProcessInfo.m_CPUUsage = CPUUsage.GetUsage();

	// Retrieve private committed memory usage
	PROCESS_MEMORY_COUNTERS_EX ProcessMemoryCounters;
	ProcessMemoryCounters.cb = sizeof(ProcessMemoryCounters);
	if (GetProcessMemoryInfo(GetCurrentProcess(), reinterpret_cast<PROCESS_MEMORY_COUNTERS*>(&ProcessMemoryCounters), sizeof(ProcessMemoryCounters)))
		ProcessInfo.m_PrivateMemoryUsageKB = int(ProcessMemoryCounters.PrivateUsage / 1024);

	return ProcessInfo;
}

// ----------------------------------------------------------------
// Function:	GetProcessArguments
// Description:	Returns the raw command line, so the arguments are never reconstructed from ppArgs
// ----------------------------------------------------------------
FString FPlatform::GetProcessArguments(int /*nArgs*/, const char** /*ppArgs*/)
{
	// The raw command line is exact under cmd, which passes quotes through to the process verbatim
	const char* pChar = ::GetCommandLineA();
	if (pChar == nullptr)
		return "";

	// Skip the executable, which uses different quoting rules than the arguments
	while (*pChar == ' ' || *pChar == '\t')
		pChar++;

	if (*pChar == '"')
	{
		// A quoted image name ends at the next quote, escape sequences are not processed
		pChar++;
		while (*pChar != 0 && *pChar != '"')
			pChar++;
		if (*pChar == '"')
			pChar++;
	}
	else
	{
		while (*pChar != 0 && *pChar != ' ' && *pChar != '\t')
			pChar++;
	}

	while (*pChar == ' ' || *pChar == '\t')
		pChar++;

	return pChar;
}

// ----------------------------------------------------------------
// Function:	IsDebuggerPresent
// Description:	N/A
// ----------------------------------------------------------------
bool FPlatform::IsDebuggerPresent()
{
	return ::IsDebuggerPresent() != 0;
}

// ----------------------------------------------------------------
// Function:	GetUserPreferenceDirectoryNative
// Description:	N/A
// ----------------------------------------------------------------
FPath FPlatform::GetUserPreferenceDirectoryNative(const FString& Organization, const FString& AppName)
{
	const FString SubPath = Organization.IsEmpty() ? AppName : FStringFormat("%s/%s", Organization.GetPtr(), AppName.GetPtr());
	const char* pAppData = getenv("APPDATA");
	return FPath::ConstructDirectory(FStringFormat("%s/%s/", pAppData ? pAppData : ".", SubPath.GetPtr()));
}

#endif
