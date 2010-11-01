// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// File: system.h
//
// Copyright (C) Markus Buretorp
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

#ifndef FRAMEWORK_SYSTEM_H
#define FRAMEWORK_SYSTEM_H

#include <framework/base/base.h>
#include <framework/base/signal.h>
#include <framework/base/string.h>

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

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Class:		FSignalContext
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
class FSignalContext
{
public:
	static FSignal0 ms_AbortSignal;
};

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Class:		FByteSwapper
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
template <typename T, int TSIZE>
class FByteSwapper
{
public:
	static void Swap(T& v)
	{
		T Copy = v;

		int8* pSrc = (int8*)&Copy + TSIZE - 1;
		int8* pDst = (int8*)&v;

		for (int i = 0; i < TSIZE; i++)
			*pDst++ = *pSrc--;
	}
};

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Class:		FByteSwapper
// Description: 8-bit
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
template <typename T>
class FByteSwapper<T, 1>
{
public:
	static void Swap(T& v) { }
};

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Class:		FByteSwapper
// Description: 16-bit integer
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
template <typename T>
class FByteSwapper<T, 2>
{
public:
	static void Swap(T& v) { v = (v>>8)|((v&0xFF)<<8); }
};

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Class:		FByteSwapper
// Description: 32-bit integer
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
template <>
class FByteSwapper<int32, 4>
{
public:
	static void Swap(int32& v) { v = ((v>>24)|((v&0xFF0000)>>8)|((v&0xFF00)<<8)|((v&0xFF)<<24)); }
};

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Class:		FByteSwapper
// Description: 32-bit integer
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
template <>
class FByteSwapper<uint32, 4>
{
public:
	static void Swap(uint32& v) { v = ((v>>24)|((v&0xFF0000)>>8)|((v&0xFF00)<<8)|((v&0xFF)<<24)); }
};

#if defined F_CPU_ENDIAN_LITTLE
	template<class T> void FByteSwapLEtoCPU(T& v) { }
	template<class T> void FByteSwapBEtoCPU(T& v) { FByteSwapper<T, sizeof(T)>::Swap(v); }
	template<class T> void FByteSwapCPUtoLE(T& v) { }
	template<class T> void FByteSwapCPUtoBE(T& v) { FByteSwapper<T, sizeof(T)>::Swap(v); }
#elif defined F_CPU_ENDIAN_BIG
	template<class T> void FByteSwapLEtoCPU(T& v) { FByteSwapper<T, sizeof(T)>::Swap(v); }
	template<class T> void FByteSwapBEtoCPU(T& v) { }
	template<class T> void FByteSwapCPUtoLE(T& v) { FByteSwapper<T, sizeof(T)>::Swap(v); }
	template<class T> void FByteSwapCPUtoBE(T& v) { }
#else
#	error "CPU endian not defined"
#endif

#endif
