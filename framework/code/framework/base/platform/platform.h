// ----------------------------------------------------------------
// File: platform.h
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#pragma once

#include <framework/base/class.h>
#include <framework/base/container/path.h>
#include <framework/base/time/date.h>
#include <framework/base/time/time.h>
#include <framework/base/time/timeofday.h>

struct FSystemInfo;

// ----------------------------------------------------------------
// Struct:		FProcessInfo
// Description:	N/A
// ----------------------------------------------------------------
struct FProcessInfo
{
	// Process CPU usage estimate in percent
	int m_CPUUsage = - 1;
	// Private committed memory usage in kibibytes on Windows and private resident memory usage on Linux and FreeBSD
	int m_PrivateMemoryUsageKB = -1;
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
	// Returns the process arguments excluding the executable, formatted for copy and paste into the host command line
	static FString GetProcessArguments(int nArgs, const char** ppArgs);

	// Suspend execution of the current thread for the specified time
	static void ThreadSleep(FDuration Duration);
	// Yield execution of the current thread in favor for other threads
	static void ThreadYield();
	// Returns the current thread identifier
	static FThreadId GetCallingThreadId();

	// Returns the current value of the high resolution counter. Counter epoch differs from GetMonotonicTime, so the two must never be mixed
	static uint64 GetPerformanceCounter();
	// Returns the count per second of the high resolution counter
	static uint64 GetPerformanceFrequency();
	// Returns the current time from a monotonic clock with nanosecond precision
	static FTime GetMonotonicTime();
	// Returns the current time as seconds since the Unix epoch
	static int64 GetUnixTime();
	// Returns the current local date and time of day from a single sample, leaving both untouched on failure
	static bool GetLocalDateAndTime(FDate& rDate, FTimeOfDay& rTimeOfDay);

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
