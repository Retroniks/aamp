// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// File: system.h
//
// Copyright (C) Markus Buretorp
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

#ifndef FRAMEWORK_SYSTEM_H
#define FRAMEWORK_SYSTEM_H

#include "base.h"
#include "signal.h"
#include "string.h"

// ----------------------------------------------------------------
// System initialization

// Initializes the target system
void FSystemInitilize();
// Finalizes the target system
void FSystemFinalize();

// ----------------------------------------------------------------
// Operating System

// Returns the local time
void FGetLocalTime(int& rHour, int& rMin, int& rSec);
// Returns the local date
void FGetLocalDate(int& rYear, int& rMonth, int& rDay);
// Returns the elapsed time since program start in 32-bit precision
fp32 FGetTime32();
// Returns the elapsed time since program start in 64-bit precision
fp64 FGetTime64();
// Trace a message (to stdout, loggers etc)
void FTraceMsg(const char* pFormat, ...);
// Copy a file
bool FFileCopy(const FString& SourceFile, const FString& DestFile);
// Checks if a file exists
bool FFileExist(const FString& Filename);
// Creates a new directory
bool FCreateDirectory(const FString& Directory);
// Set current working directory
void FSetCurrentDirectory(const FString& Path);
// Traverse all files in a directory and subdirectories
bool FTraverseDirectory(const class FFilePath&, bool bRecursive, class FTraverseCallback*);


// ----------------------------------------------------------------
// CPU
int						FGetNumProcessors();
template <class T> void	FByteSwapLEtoCPU(T& v);
template <class T> void	FByteSwapBEtoCPU(T& v);
template <class T> void	FByteSwapCPUtoLE(T& v);
template <class T> void	FByteSwapCPUtoBE(T& v);

//////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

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
#error "CPU endian not defined"
#endif

#endif
