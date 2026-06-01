// ----------------------------------------------------------------
// File: base_posix_platform.cpp
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#if defined F_PLATFORM_NIX

#include <cstdio>
#include <cstdlib>
#include <ctime>
#include <sys/signal.h>
#include <framework/base/system/system.h>
#include <framework/base/container/path.h>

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
	signal(SIGHUP, SignalCallback_Break);
	signal(SIGINT, SignalCallback_Break);
	signal(SIGTERM, SignalCallback_Break);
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
}

// ----------------------------------------------------------------
// Function:	Trace
// Description:	N/A
// ----------------------------------------------------------------
void FPlatform::Trace(const char* pMessage, int Length)
{
	// Write to stdout
	std::fwrite(pMessage, 1, Length, stdout);
}

// ----------------------------------------------------------------
// Function:	GetProcessInfo
// Description:	N/A
// ----------------------------------------------------------------
FProcessInfo FPlatform::GetProcessInfo()
{
	FProcessInfo ProcessInfo;
	ProcessInfo.m_CPUUsage = 0;
	ProcessInfo.m_MemoryUsageKB = 0;

	return ProcessInfo;
}

// ----------------------------------------------------------------
// Function:	GetLocalTime
// Description:	N/A
// ----------------------------------------------------------------
void FPlatform::GetLocalTime(int& rHour, int& rMin, int& rSec)
{
	const time_t t = time(nullptr);

	tm tinfo;
	localtime_r(&t, &tinfo);

	rHour = tinfo.tm_hour;
	rMin = tinfo.tm_min;
	rSec = tinfo.tm_sec;
}

// ----------------------------------------------------------------
// Function:	GetLocalDate
// Description:	N/A
// ----------------------------------------------------------------
void FPlatform::GetLocalDate(int& rYear, int& rMonth, int& rDay)
{
	const time_t t = time(nullptr);

	tm tinfo;
	localtime_r(&t, &tinfo);

	rYear = tinfo.tm_year + 1900;
	rMonth = tinfo.tm_mon + 1;
	rDay = tinfo.tm_mday;
}

// ----------------------------------------------------------------
// Function:	IsDebuggerPresent
// Description:	N/A
// ----------------------------------------------------------------
bool FPlatform::IsDebuggerPresent()
{
#ifdef F_RELEASE
	return false;
#else
	return true;
#endif
}

#ifndef F_WITH_SDL3
// ----------------------------------------------------------------
// Function:	GetUserPreferenceDirectory
// Description:	N/A
// ----------------------------------------------------------------
FPath FPlatform::GetUserPreferenceDirectory(const FString& Organization, const FString& AppName)
{
	const FString SubPath = Organization.IsEmpty() ? AppName : FStringFormat("%s/%s", Organization.GetPtr(), AppName.GetPtr());
	const char* pXdgDataHome = getenv("XDG_DATA_HOME");
	const char* pHome = getenv("HOME");
	if (pXdgDataHome != nullptr && *pXdgDataHome != '\0')
		return FPath::ConstructDirectory(FStringFormat("%s/%s/", pXdgDataHome, SubPath.GetPtr()));
	return FPath::ConstructDirectory(FStringFormat("%s/.local/share/%s/", pHome ? pHome : ".", SubPath.GetPtr()));
}
#endif

#endif
