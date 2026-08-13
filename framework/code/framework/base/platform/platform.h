// ----------------------------------------------------------------
// File: platform.h
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#pragma once

#include <framework/base/class.h>
#include <framework/base/container/path.h>
#include <framework/base/time/time.h>

struct FSystemInfo;

// ----------------------------------------------------------------
// Struct:		FProcessInfo
// Description:	N/A
// ----------------------------------------------------------------
struct FProcessInfo
{
	FProcessInfo() : m_CPUUsage(-1), m_PrivateMemoryUsageKB(-1) { }

	// Process CPU usage estimate in percent
	int m_CPUUsage;
	// Private committed memory usage in kibibytes on Windows and private resident memory usage on Linux and FreeBSD
	int m_PrivateMemoryUsageKB;
};

// ----------------------------------------------------------------
// Class:		FPlatform
// Description:	Stateless static interface to platform services
// ----------------------------------------------------------------
class FPlatform
{
	friend class FSystem;

public:
	// Trace message to stdout and debugger
	static void Trace(const char* pMessage);
	// Trace message to stdout and debugger. Use this function if the string length is known beforehand
	static void Trace(const char* pMessage, int Length);

	// Returns process resource usage
	static FProcessInfo GetProcessInfo();

	// Suspend execution of the current thread for the specified time
	static void ThreadSleep(FDuration Duration);
	// Yield execution of the current thread in favor for other threads
	static void ThreadYield();
	// Returns the current thread identifier
	static FThreadId GetCallingThreadId();

	// Returns the current value of the high resolution counter
	static uint64 GetPerformanceCounter();
	// Returns the count per second of the high resolution counter
	static uint64 GetPerformanceFrequency();
	// Returns the elapsed time since program start in seconds
	static FTime GetTime();
	// Returns the local time as seconds since the Unix epoch
	static int64 GetLocalTime();
	// Returns the local time
	static void GetLocalTime(int& rHour, int& rMin, int& rSec);
	// Returns the local date
	static void GetLocalDate(int& rYear, int& rMonth, int& rDay);

	// Set clipboard text
	static void SetClipboardText(const FString&);
	// Get clipboard text
	static FString GetClipboardText();

	// Returns the user-writable preferences directory for the given organization and application name (organization may be empty)
	static FPath GetUserPreferenceDirectory(const FString& Organization, const FString& AppName);

	// Returns true if a debugger is present
	static bool IsDebuggerPresent();

private:
	// Initialize the platform layer
	static void Initialize();
	// Initialize the platform layer (called after Initialize, fills system info)
	static void Initialize2(FSystemInfo* pSystemInfo);
	// Initialize the platform layer (called after Initialize2)
	static void Initialize3();
	// Shut down the platform layer
	static void Finalize();
	// Shut down the platform layer (called after Finalize)
	static void Finalize2();

	// Returns the native OS user-writable preferences directory
	static FPath GetUserPreferenceDirectoryNative(const FString& Organization, const FString& AppName);
};
