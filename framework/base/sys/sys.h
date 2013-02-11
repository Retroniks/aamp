// ----------------------------------------------------------------
// File: sys.h
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#pragma once

#include <framework/base/class.h>
#include <framework/base/adt/string.h>
#include <framework/base/sys/mutex.h>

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
// Class:		FSystemInfo
// Description: N/A
// ----------------------------------------------------------------
struct FSystemInfo
{
	// Path to executable
	FString m_ExePath;
	// Number of hardware threads
	int32 m_nHardwareThreads;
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
	template <typename T> T* GetSubsystem();
	// Update all subsystems
	void Update(const FStepInfo&);

	// Post a message to all subsystems
	void BroadcastMessage(const FSystemMessage&);
	// Retrieve system info
	const FSystemInfo* GetInfo() const { return &m_SystemInfo; }

	// Returns the global system instance
	static FSystem& GetInstance();

	// Trace message (stdout and loggers)
	static void Trace(const char* pMsg);

	// Suspend execution of the current thread for the specified time
	static void ThreadSleep(fp32 Seconds);
	// Yield execution of the current thread in favor for other threads
	static void ThreadYield();
	// Returns the current thread ID
	static int ThreadGetID();

	// Returns the elapsed time since program start in seconds
	static fp64 GetTime();
	// Returns the local time
	static int64 GetLocalTime();
	// Returns the local time
	static void GetLocalTime(int& rHour, int& rMin, int& rSec);
	// Returns the local date
	static void GetLocalDate(int& rYear, int& rMonth, int& rDay);

	// Copy a file
	static bool FileCopy(const FString& SourceFile, const FString& DestFile);
	// Checks if a file exists
	static bool FileExist(const FString& Filename);
	// Creates a new directory
	static bool DirectoryCreate(const FString& Directory);
	// Set current working directory
	static void DirectoryChange(const FString& Path);
	// Traverse all files in a directory and subdirectories
	static bool DirectoryTraverse(const class FPath&, bool bRecursive, class FTraverseCallback*);
	// Returns the current working directory
	static FString DirectoryGetCurrent();

	// Set clipboard text
	static void ClipboardSetText(const FString&);
	// Get clipboard text
	static FString ClipboardGetText();

private:
	// Initializes target platform
	void PlatformInitialize();
	// Initializes target platform, called after PlatformInitialize
	void PlatformInitialize2();
	// Finalizes target platform
	void PlatformFinalize();
	// Finalizes target platform, called after PlatformFinalize
	void PlatformFinalize2();

private:
	FSystemInfo m_SystemInfo;
	FScopePtr<FMutex> m_MessageMutex;
	FArrayPOD<FSubsystem*> m_Subsystems;
};

// ----------------------------------------------------------------
// Function:	GetSubsystem
// Description: N/A
// ----------------------------------------------------------------
template <typename T>
T* FSystem::GetSubsystem()
{
	for (int i = m_Subsystems.GetLength(); i--;)
	{
		if (m_Subsystems[i]->IsClass<T>())
			return static_cast<T*>(m_Subsystems[i]);
	}

	return nullptr;
}

// ----------------------------------------------------------------
// Class:		FTraverseCallback
// Description: N/A
// ----------------------------------------------------------------
class FTraverseCallback
{
public:
	virtual ~FTraverseCallback() { }
	virtual void OnFile(const FPath& ParentDirectory, const char* pName) { }
	virtual void OnDirectory(const FPath& ParentDirectory, const char* pName) { }
	virtual void OnLeaveDirectory() { }
};

// ----------------------------------------------------------------
// Class:		FFileCollector
// Description: N/A
// ----------------------------------------------------------------
class FFileCollector : public FTraverseCallback
{
public:
	FFileCollector(bool bAbsolute) : m_bAbsolute(bAbsolute) { }

	void OnFile(const FPath& ParentDirectory, const char* pName);

	FArray<FString> m_Files;

private:
	bool m_bAbsolute;
};
