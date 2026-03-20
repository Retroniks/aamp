// ----------------------------------------------------------------
// File: system.h
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#pragma once

#include <framework/base/class.h>
#include <framework/base/types/uniqueptr.h>
#include <framework/base/container/path.h>
#include <framework/base/time/time.h>
#include <framework/base/concurrency/mutex.h>
#include "subsystem.h"

class FSystem;
class FStepInfo;

// ----------------------------------------------------------------
// Struct:		FSystemInfo
// Description: N/A
// ----------------------------------------------------------------
struct FSystemInfo
{
	// Path to executable directory
	FPath m_ExeDirectoryPath;
	// String describing the system (OS, CPU etc)
	FString m_PlatformString;
	// String describing the compilation defines used
	FString m_DefinesUsed;
	// Number of hardware threads
	int32 m_nHardwareThreads;
};

// ----------------------------------------------------------------
// Struct:		FSystemInfo
// Description: N/A
// ----------------------------------------------------------------
struct FProcessInfo
{
	FProcessInfo() : m_CPUUsage(-1), m_MemoryUsageKB(-1) { }

	// Process CPU usage estimate in percent
	int m_CPUUsage;
	// Process memory usage in kibibytes
	int m_MemoryUsageKB;
};

// ----------------------------------------------------------------
// Struct:		FSystemMessage
// Description:	N/A
// ----------------------------------------------------------------
struct FSystemMessage
{
	enum LType
	{
		BREAK,					// ^C or ^Break was pressed
		TERMINATE,				// Request to terminate application
		DEVICE_CHANGE,			// A change to the hardware configuration
		DISPLAY_MODE_CHANGE,	// A change to the display mode
		CONSOLE_SIZE_CHANGE,	// A change to the console size
	};

	// Type
	LType m_Type;
	// Parameters
	int32 m_aParameters[3];
};

// ----------------------------------------------------------------
// Class:		FStackTrace
// Description:	N/A
// ----------------------------------------------------------------
struct FStackTrace
{
	struct LFrame
	{
		char m_Name[64];
	};

	LFrame* m_pFrames = nullptr;
	uint32 m_nFrames = 0;
};

// ----------------------------------------------------------------
// Class:		FSystem
// Description:	Represent the underlying platform/OS
//				Completely thread-safe
// ----------------------------------------------------------------
class FSystem
{
public:
	FSystem();
	~FSystem();

	// Add subsystem instance
	void AddSubsystem(FSubsystem*);
	// Remove subsystem instance
	void RemoveSubsystem(FSubsystem*);
	// Returns a pointer to the subsystem of the specified type
	template <typename T> T* FindSubsystem();
	// Update all subsystems
	void Update(const FStepInfo&);

	// Post a message to all subsystems
	void BroadcastMessage(const FSystemMessage&);
	// Retrieve system info
	const FSystemInfo& GetInfo() const { return *m_SystemInfo; }
	// Retrieve process info
	static FProcessInfo GetProcessInfo();

	// Returns the global system instance
	static FSystem& GetInstance();

	// Trace message to stdout and debugger
	static void Trace(const char* pMessage);
	// Trace message to stdout and debugger. Use this function if the string length is known beforehand
	static void Trace(const char* pMessage, int Length);

	// Capture current stack trace
	static FStackTrace StackTraceCapture();
	// Free a captured stack trace
	static void StackTraceFree(FStackTrace&);

	// Suspend execution of the current thread for the specified time
	static void ThreadSleep(FDuration Duration);
	// Yield execution of the current thread in favor for other threads
	static void ThreadYield();
	// Returns the current thread identifier
	static FThreadId GetCallingThreadId();
	// Returns true if the calling thread is the main thread
	static bool IsMainThread() { return GetCallingThreadId() == GetInstance().m_MainThreadId; }

	// Returns the current value of the high resolution counter
	static uint64 GetPerformanceCounter();
	// Returns the count per second of the high resolution counter
	static uint64 GetPerformanceFrequency();
	// Returns the elapsed time since program start in seconds
	static FTime GetTime();
	// Returns the local time
	static int64 GetLocalTime();
	// Returns the local time
	static void GetLocalTime(int& rHour, int& rMin, int& rSec);
	// Returns the local date
	static void GetLocalDate(int& rYear, int& rMonth, int& rDay);

	// Set clipboard text
	static void SetClipboardText(const FString&);
	// Get clipboard text
	static FString GetClipboardText();

	// Returns true if a debugger is present
	static bool IsDebuggerPresent();

private:
	// Initializes target platform
	void PlatformInitialize();
	// Initializes target platform, called after PlatformInitialize
	void PlatformInitialize2();
	// Initializes target platform, called after PlatformInitialize2
	void PlatformInitialize3();
	// Finalizes target platform
	void PlatformFinalize();
	// Finalizes target platform, called after PlatformFinalize
	void PlatformFinalize2();

private:
	FUniquePtr<FMutex> m_MessageMutex;
	FUniquePtr<FSystemInfo> m_SystemInfo;
	FArray<FSubsystem*> m_Subsystems;
	FThreadId m_MainThreadId;
};

// ----------------------------------------------------------------
// Function:	FindSubsystem
// Description: N/A
// ----------------------------------------------------------------
template <typename T>
T* FSystem::FindSubsystem()
{
	for (int i = m_Subsystems.GetNum(); i--;)
	{
		if (m_Subsystems[i]->IsClass<T>())
			return static_cast<T*>(m_Subsystems[i]);
	}

	return nullptr;
}
