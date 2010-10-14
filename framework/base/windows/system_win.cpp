// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// File: system_win.cpp
// Note: All windows specific code goes here
//
// Copyright (C) Markus Buretorp
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

#ifdef F_PLATFORM_WINDOWS

#include <cstdio>
#include <cstdlib>

#include <framework/base/libc.h>
#include <framework/base/signal.h>
#include <framework/base/system.h>
#include <framework/base/tracelog.h>
#include <framework/base/filepath.h>
#include <framework/system/atomic.h>

// Feel the pain of including windows.h, ARGH
#define WIN32_LEAN_AND_MEAN
#define WIN32_EXTRA_LEAN
#define VC_EXTRA_LEAN
#include <signal.h>
#include <windows.h>

int main(int nArgs, char** ppArgs);

//	int64 g_TimeStart;
FSignal0 g_AbortSignal;

static struct SSignalHandler
{
	static void AbortSignalCallback(int)
	{
		g_AbortSignal();
		exit(1);
	}

	SSignalHandler()
	{
		signal(SIGINT, AbortSignalCallback);
		signal(SIGBREAK, AbortSignalCallback);
	}
} g_SignalHandler;

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	FTraverseDirectory
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
bool FTraverseDirectory(const FFilePath& PathPattern, bool bRecursive, FTraverseCallback* pCallback)
{
	FString Path = PathPattern.GetPath();
	FString Pattern = PathPattern.GetFile();

	if (Pattern.IsEmpty())
		Pattern = "*.*";

	WIN32_FIND_DATA File;

	// Find files
	{
		HANDLE hHandle = FindFirstFileA((Path + Pattern).GetPtr(), &File);

		if (hHandle != INVALID_HANDLE_VALUE) do
		{
			if (File.cFileName[0] == '.' || (File.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY))
				continue;

			pCallback->OnFile(Path, File.cFileName);
		}
		while (FindNextFileA(hHandle, &File));

		FindClose(hHandle);
	}

	// Find directories
	if (bRecursive)
	{
		HANDLE hHandle = FindFirstFileA((Path + "*.").GetPtr(), &File);

		if (hHandle != INVALID_HANDLE_VALUE) do
		{
			if (File.cFileName[0] == '.' || !(File.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY))
				continue;

			pCallback->OnDirectory(Path, File.cFileName);

			FString SubDirectory;
			SubDirectory += File.cFileName;
			SubDirectory += "/";

			FFilePath NewPathPattern = Path;
			NewPathPattern.Concat(SubDirectory);
			NewPathPattern.SetFile(Pattern);

			FTraverseDirectory(NewPathPattern, true, pCallback);

			pCallback->OnLeaveDirectory();
		}
		while (FindNextFileA(hHandle, &File));

		FindClose(hHandle);
	}

	return true;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	FFileCopy
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
bool FFileCopy(const FString& SourceFile, const FString& DestFile)
{
	return CopyFileA(SourceFile.GetPtr(), DestFile.GetPtr(), false) != 0;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	FCreateDirectory
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
bool FCreateDirectory(const FString& Directory)
{
	return CreateDirectoryA(Directory.GetPtr(), 0x0) != 0;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	FSetCurrentDirectory
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void FSetCurrentDirectory(const FString& Path)
{
	SetCurrentDirectoryA(Path.GetPtr());
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	FTraceMsg
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void FTraceMsg(const char* pFormat, ...)
{
	const int BufferSize = 4096;
	static char pBuffer[BufferSize];

	va_list ArgList;
	va_start(ArgList, pFormat);
	FCStringFormatArgList(pBuffer, BufferSize, pFormat, ArgList);
	va_end(ArgList);

	printf(pBuffer);
	OutputDebugStringA(pBuffer);

	FTraceLog::OnTrace(pBuffer);
}

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	FSystemInitilize
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void FSystemInitilize()
{
//	QueryPerformanceCounter((LARGE_INTEGER *)&g_TimeStart);
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	FSystemFinalize
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void FSystemFinalize()
{
}

//// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
//// Function:	OS_Sleep
//// Description: N/A
//// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
//void OS_Sleep(fp32 Seconds)
//{
//	DWORD t;
//
//	if (Seconds <= 0.0f)
//		t = 0;
//	else if (Seconds < 0.001f)
//		t = 1;
//	else if (Seconds > 2147483647.0f)
//		t = 2147483647;
//	else
//		t = (DWORD)(Seconds*1000.0f + 0.5f);
//
//	Sleep(t);
//}

//// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
//// Function:	OS_GetTime32
//// Description: N/A
//// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
//fp32 OS_GetTime32()
//{
//	int64 Time;
//	int64 Freq;
//
//	QueryPerformanceCounter((LARGE_INTEGER *)&Time);
//	QueryPerformanceFrequency((LARGE_INTEGER *)&Freq);
//
//	return fp32(Time - g_TimeStart) / Freq;
//}
//
//// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
//// Function:	OS_GetTime64
//// Description: N/A
//// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
//fp64 OS_GetTime64()
//{
//	int64 Time;
//	int64 Freq;
//
//	QueryPerformanceCounter((LARGE_INTEGER *)&Time);
//	QueryPerformanceFrequency((LARGE_INTEGER *)&Freq);
//
//	return fp64(Time - g_TimeStart) / Freq;
//}

/*
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	Mutex_Create
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
MutexT Mutex_Create()
{
	CRITICAL_SECTION *pCS;

	pCS = (CRITICAL_SECTION *)malloc( sizeof(CRITICAL_SECTION) );
	if (!pCS)
	{
		F_BREAKPOINT;
		return SYS_MUTEX_INVALID;
	}

	InitializeCriticalSection(pCS);

	return (MutexT)pCS;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	Mutex_Destroy
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void Mutex_Destroy(MutexT hMutex)
{
	F_ASSERT(hMutex != SYS_MUTEX_INVALID);

	DeleteCriticalSection((CRITICAL_SECTION *)hMutex);
	free((void*)hMutex);
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	Mutex_Lock
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void Mutex_Lock(MutexT hMutex)
{
	F_ASSERT(hMutex != SYS_MUTEX_INVALID);
	EnterCriticalSection((CRITICAL_SECTION *)hMutex);
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	Mutex_Unlock
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void Mutex_Unlock(MutexT hMutex)
{
	F_ASSERT(hMutex != SYS_MUTEX_INVALID);
	LeaveCriticalSection((CRITICAL_SECTION *)hMutex);
}
*/

F_STATICASSERT(sizeof(atomic_int32) == sizeof(volatile long));
F_STATICASSERT(sizeof(atomic_uint32) == sizeof(volatile long));

int32 FAtomicIncrement     		(atomic_int32& rDst)							{ return InterlockedIncrement((volatile long*)&rDst) - 1; }
int32 FAtomicDecrement     		(atomic_int32& rDst)							{ return InterlockedDecrement((volatile long*)&rDst) + 1; }
int32 FAtomicAdd           		(atomic_int32& rDst, int32 Add)					{ return InterlockedExchangeAdd((volatile long*)&rDst,  Add); }
int32 FAtomicSub           		(atomic_int32& rDst, int32 Sub)					{ return InterlockedExchangeAdd((volatile long*)&rDst, -(int32)Sub); }
int32 FAtomicExchange      		(atomic_int32& rDst, int32 Val)					{ return InterlockedExchange((volatile long*)&rDst, Val); }
int32 FAtomicCompareExchange	(atomic_int32& rDst, int32 Cmp, int32 Val)		{ return InterlockedCompareExchange((volatile long*)&rDst, Val, Cmp); }

uint32 FAtomicIncrement     	(atomic_uint32& rDst)							{ return InterlockedIncrement((volatile long*)&rDst) - 1; }
uint32 FAtomicDecrement     	(atomic_uint32& rDst)							{ return InterlockedDecrement((volatile long*)&rDst) + 1; }
uint32 FAtomicAdd           	(atomic_uint32& rDst, uint32 Add)				{ return InterlockedExchangeAdd((volatile long*)&rDst,  Add); }
uint32 FAtomicSub           	(atomic_uint32& rDst, uint32 Sub)				{ return InterlockedExchangeAdd((volatile long*)&rDst, -(int32)Sub); }
uint32 FAtomicExchange      	(atomic_uint32& rDst, uint32 Val)				{ return InterlockedExchange((volatile long*)&rDst, Val); }
uint32 FAtomicCompareExchange	(atomic_uint32& rDst, uint32 Cmp, uint32 Val)	{ return InterlockedCompareExchange((volatile long*)&rDst, Val, Cmp); }

void* FAtomicExchange			(atomic_voidp& rDst, void* Val)					{ return InterlockedExchangePointer((volatile PVOID*)&rDst, Val); }
void* FAtomicCompareExchange	(atomic_voidp& rDst, void* Cmp, void* Val)		{ return InterlockedCompareExchangePointer((volatile PVOID*)&rDst, Val, Cmp); }

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	WinMain
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
int __stdcall WinMain(__in HINSTANCE hInstance, __in_opt HINSTANCE hPrevInstance, __in_opt LPSTR lpCmdLine, __in int nShowCmd)
{
	FArray<FString> Args;
	FArrayInplace<char*, 16, true> ArgsPtr;
	{
		FString ArgString = GetCommandLine();
		ArgString.Split(Args);
	}

	for (int i = 0; i < Args.GetSize(); i++)
		ArgsPtr.PushBack(Args[i].GetPtr());

	return main(Args.GetSize(), ArgsPtr.GetPtr());
}

#endif
