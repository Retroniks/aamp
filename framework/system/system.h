// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// File: system.h
//
// Copyright (C) Markus Buretorp
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

#pragma once

#include <framework/base/base.h>
#include <framework/base/signal.h>
#include <framework/base/adt/string.h>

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
// Class:		FSystem
// Description: Target system abstraction layer
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
class FSystem
{
public:
	// Initializes the target system
	static void Initilize();
	// Finalizes the target system
	static void Finalize();
	// Retrieve system info
	static const FSystemInfo* GetInfo();

	// Trace message (stdout and loggers)
	static void Trace(const char* pFormat, ...);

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
	static bool DirectoryTraverse(const class FFilePath&, bool bRecursive, class FTraverseCallback*);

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
	virtual void OnFile(const FFilePath& ParentDirectory, const char* pName) { }
	virtual void OnDirectory(const FFilePath& ParentDirectory, const char* pName) { }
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

	void OnFile(const FFilePath& ParentDirectory, const char* pName);

	FArray<FString> m_Files;

private:
	bool m_bAbsolute;
};
