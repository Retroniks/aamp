// ----------------------------------------------------------------
// File: sys.h
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#pragma once

#include <framework/base/class.h>
#include <framework/base/types/scopeptr.h>
#include <framework/base/containers/path.h>
#include <framework/base/time/time.h>
#include <framework/base/concurrency/mutex.h>

class FSystem;
class FStepInfo;
class FSubsystem;

enum
{
	F_SYSTEM_MSG_BREAK,			// ^C or ^Break was pressed
	F_SYSTEM_MSG_TERMINATE,		// Request to terminate application
	F_SYSTEM_MSG_DISPLAYCHANGE,	// A change to the display mode
	F_SYSTEM_MSG_DEVICECHANGE,	// A change to the hardware configuration
};

// ----------------------------------------------------------------
// Struct:		FSystemInfo
// Description: N/A
// ----------------------------------------------------------------
struct FSystemInfo
{
	// Path to executable directory
	FPath m_ExeDirectoryPath;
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
// Class:		FSystemMessage
// Description:	N/A
// ----------------------------------------------------------------
class FSystemMessage
{
public:
	FSystemMessage(int32 Msg, int32 Param0 = 0, int32 Param1 = 0, int32 Param2 = 0);

	// Message type
	int32 m_Type;
	// Message parameters
	int32 m_Param[3];
};

// ----------------------------------------------------------------
// Class:		FSubsystem
// Description:	Subsystem base class
// ----------------------------------------------------------------
class FSubsystem : public FClass
{
	F_CLASS_DECLARE(FSubsystem, FClass);

public:
	FSubsystem();
	~FSubsystem();

	// System message
	virtual void OnSystemMessage(const FSystemMessage&) pure;
	// Update frame
	virtual void OnSystemUpdate(const FStepInfo&) { }
	// Returns the system instance
	FSystem& GetSystem() { return *m_pSystem; }

protected:
	FSystem* const m_pSystem;
};

// ----------------------------------------------------------------
// Class:		FSystem
// Description:	N/A
// ----------------------------------------------------------------
struct FStackTrace
{
	struct LFrame
	{
		char m_Name[64];
	};

	LFrame* m_pFrames;
	uint32 m_nFrames;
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

	// Trace message (stdout and loggers)
	static void Trace(const char* pMsg);
	
	// Capture current stack trace
	static FStackTrace StackTraceCapture();
	// Free a captured stack trace
	static void StackTraceFree(FStackTrace&);

	// Suspend execution of the current thread for the specified time
	static void ThreadSleep(fp32 Seconds);
	// Yield execution of the current thread in favor for other threads
	static void ThreadYield();
	// Returns the current thread ID
	static FThreadID GetCallingThreadID();
	// Returns true if the calling thread is the main thread
	static bool IsMainThread() { return GetCallingThreadID() == GetInstance().m_MainThreadID; }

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
	// Initializes target platform, called after PlatformInitialize3
	void PlatformInitialize3();
	// Finalizes target platform
	void PlatformFinalize();
	// Finalizes target platform, called after PlatformFinalize
	void PlatformFinalize2();

private:
	FScopePtr<FMutex> m_MessageMutex;
	FScopePtr<FSystemInfo> m_SystemInfo;
	FArrayPOD<FSubsystem*> m_Subsystems;
	FThreadID m_MainThreadID;
};

// ----------------------------------------------------------------
// Function:	FindSubsystem
// Description: N/A
// ----------------------------------------------------------------
template <typename T>
T* FSystem::FindSubsystem()
{
	for (int i = m_Subsystems.GetLength(); i--;)
	{
		if (m_Subsystems[i]->IsClass<T>())
			return static_cast<T*>(m_Subsystems[i]);
	}

	return nullptr;
}
