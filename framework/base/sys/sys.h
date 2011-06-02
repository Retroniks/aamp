// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// File: sys.h
//
// Copyright (C) Markus Buretorp
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

#pragma once

#include <framework/base/class.h>
#include <framework/base/signal.h>
#include <framework/base/adt/string.h>
#include <framework/base/sys/thread.h>

enum
{
	F_SYSTEM_MSG_DISPLAYCHANGE,	// A change to the display mode
	F_SYSTEM_MSG_DEVICECHANGE,	// A change to the hardware configuration
	F_SYSTEM_MSG_TERMINATE,		// Request to terminate the application
};

class FSystem;
class FSubsystem;

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Class:		FSystemInfo
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
struct FSystemInfo
{
	// Path to executable
	FString m_ExePath;
	// Number of hardware threads
	int32 m_nHardwareThreads;
};

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Class:		FSystemMessage
// Description:	N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
class FSystemMessage
{
public:
	FSystemMessage(int32 Msg, int32 Param0 = 0, int32 Param1 = 0, int32 Param2 = 0);

	// Message type
	int32 m_Msg;
	// Message parameters
	int32 m_Param[3];
};

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Class:		FSubsystem
// Description:	Subsystem base class
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
class FSubsystem : public FClass
{
	F_CLASS_DECLARE(FSubsystem, FClass);

public:
	//FSubsystem() { FGetSystem()->AddSubsystem(this); }
	//~FSubsystem() { FGetSystem()->RemoveSubsystem(this); }

	// System message
	virtual void OnSystemMessage(const FSystemMessage&) pure;
};

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Class:		FSystem
// Description:	N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
class FSystem2
{
public:
	FSystem2();
	~FSystem2();

	// Add subsystem instance
	void AddSubsystem(FSubsystem*);
	// Remove subsystem instance
	void RemoveSubsystem(FSubsystem*);
	
	// Post a message to all subsystems
	void BroadcastMessage(const FSystemMessage&);

private:
	// Initializes target platform
	void InitializePlatform();
	// Finalizes target platform
	void FinalizePlatform();

private:
	FMutex m_MessageMutex;
	FSystemInfo m_SystemInfo;
	FArrayPOD<FSubsystem*> m_Subsystems;
};

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Class:		FSystem
// Description: Target system abstraction layer
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
class FSystem
{
public:
	// Retrieve system info
	static const FSystemInfo* GetInfo();

	// Trace message (stdout and loggers)
	static void Trace(const char* pMsg);

	// Suspend execution of the current thread for the specified time
	static void Sleep(fp32 Seconds);
	// Yield execution of the current thread in favor for other threads
	static void Yield();
	// Returns the current thread ID
	static int GetThreadID();

	// Returns the elapsed time since program start in 32-bit precision
	static fp32 GetTime32();
	// Returns the elapsed time since program start in 64-bit precision
	static fp64 GetTime64();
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

public:
	// Signals on ^C and ^Break. All listeners must be thread-safe
	static FSignal0 ms_Signal_Break;
};

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Class:		FTraverseCallback
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
class FTraverseCallback
{
public:
	virtual ~FTraverseCallback() { }
	virtual void OnFile(const FPath& ParentDirectory, const char* pName) { }
	virtual void OnDirectory(const FPath& ParentDirectory, const char* pName) { }
	virtual void OnLeaveDirectory() { }
};

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Class:		FFileCollector
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
class FFileCollector : public FTraverseCallback
{
public:
	FFileCollector(bool bAbsolute) : m_bAbsolute(bAbsolute) { }

	void OnFile(const FPath& ParentDirectory, const char* pName);

	FArray<FString> m_Files;

private:
	bool m_bAbsolute;
};
