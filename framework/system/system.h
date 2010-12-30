// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// File: system.h
//
// Copyright (C) Markus Buretorp
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

#pragma once

#include <framework/base/base.h>
#include <framework/base/signal.h>
#include <framework/base/string.h>

#ifdef F_COMPILER_CL
extern "C" _Check_return_impl_ unsigned short __cdecl _byteswap_ushort(_In_ unsigned short _Short);
extern "C" _Check_return_impl_ unsigned long  __cdecl _byteswap_ulong (_In_ unsigned long _Long);
extern "C" _Check_return_impl_ unsigned __int64 __cdecl _byteswap_uint64(_In_ unsigned __int64 _Int64);
#endif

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
// Class:		FByteSwap
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
template <typename T, int TSIZE>
class FByteSwap
{
public:
	static void Swap(T& rValue)
	{
		T Copy = rValue;

		int8* pSrc = (int8*)&Copy + TSIZE - 1;
		int8* pDst = (int8*)&rValue;

		for (int i = 0; i < TSIZE; i++)
			*pDst++ = *pSrc--;
	}
};

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Class:		FByteSwap
// Description: 8-bit
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
template <typename T>
class FByteSwap<T, 1>
{
public:
	static void Swap(T&) { }
};

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Class:		FByteSwap
// Description: 16-bit integer
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
template <typename T>
class FByteSwap<T, 2>
{
public:
	static void Swap(T& rValue)
	{
		uint16 Tmp = *(uint16*)&rValue;
#ifdef F_COMPILER_CL
		Tmp = _byteswap_ushort(Tmp);
#else
		Tmp = (Tmp>>8) | ((Tmp&0xFF)<<8);
#endif
		rValue = *(T*)&Tmp;
	}
};

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Class:		FByteSwap
// Description: 32-bit integer
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
template <typename T>
class FByteSwap<T, 4>
{
public:
	static void Swap(T& rValue)
	{
		uint32 Tmp = *(uint32*)&rValue;
#ifdef F_COMPILER_CL
		Tmp = _byteswap_ulong(Tmp);	// bswap on x86
#else
		Tmp = ((Tmp>>24) | ((Tmp&0xFF0000)>>8) | ((Tmp&0xFF00)<<8) | ((Tmp&0xFF)<<24));
#endif
		rValue = *(T*)&Tmp;
	}
};

#if defined F_CPU_ENDIAN_LITTLE
	template<class T> F_FORCEINLINE void FByteSwapLEtoCPU(T& v) { }
	template<class T> F_FORCEINLINE void FByteSwapBEtoCPU(T& v) { FByteSwap<T, sizeof(T)>::Swap(v); }
	template<class T> F_FORCEINLINE void FByteSwapCPUtoLE(T& v) { }
	template<class T> F_FORCEINLINE void FByteSwapCPUtoBE(T& v) { FByteSwap<T, sizeof(T)>::Swap(v); }
#elif defined F_CPU_ENDIAN_BIG
	template<class T> F_FORCEINLINE void FByteSwapLEtoCPU(T& v) { FByteSwap<T, sizeof(T)>::Swap(v); }
	template<class T> F_FORCEINLINE void FByteSwapBEtoCPU(T& v) { }
	template<class T> F_FORCEINLINE void FByteSwapCPUtoLE(T& v) { FByteSwap<T, sizeof(T)>::Swap(v); }
	template<class T> F_FORCEINLINE void FByteSwapCPUtoBE(T& v) { }
#else
#	error "CPU endian not defined"
#endif
