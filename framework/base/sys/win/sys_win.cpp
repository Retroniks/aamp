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
#include <framework/base/tracelog.h>
#include <framework/base/adt/filepath.h>
#include <framework/base/sys/atomic.h>
#include <framework/base/sys/sys.h>

// Feel the pain of including windows.h, ARGH
#define WIN32_LEAN_AND_MEAN
#define WIN32_EXTRA_LEAN
#define VC_EXTRA_LEAN
#include <signal.h>
#include <windows.h>
#undef Yield

#include <sdk/glfw/include/GL/glfw.h>

//	int64 g_TimeStart;
static FSystemInfo g_SystemInfo;

int main(int nArgs, char** ppArgs);

static void SignalCallback_Break(int);

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	SetupSignalCallbacks
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
static void SetupSignalCallbacks()
{
	signal(SIGINT, SignalCallback_Break);
	signal(SIGBREAK, SignalCallback_Break);
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	SignalCallback_Break
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
static void SignalCallback_Break(int)
{
	// Reset
	SetupSignalCallbacks();
	
	// Signal
	FSystem::ms_Signal_Break();
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	DirectoryTraverse
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
bool FSystem::DirectoryTraverse(const FFilePath& PathPattern, bool bRecursive, FTraverseCallback* pCallback)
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

			FSystem::DirectoryTraverse(NewPathPattern, true, pCallback);

			pCallback->OnLeaveDirectory();
		}
		while (FindNextFileA(hHandle, &File));

		FindClose(hHandle);
	}

	return true;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	FileCopy
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
bool FSystem::FileCopy(const FString& SourceFile, const FString& DestFile)
{
	return CopyFileA(SourceFile.GetPtr(), DestFile.GetPtr(), false) != 0;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	DirectoryCreate
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
bool FSystem::DirectoryCreate(const FString& Directory)
{
	return CreateDirectoryA(Directory.GetPtr(), 0x0) != 0;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	DirectoryChange
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void FSystem::DirectoryChange(const FString& Path)
{
	SetCurrentDirectoryA(Path.GetPtr());
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	Trace
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void FSystem::Trace(const char* pFormat, ...)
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
void FSystem::Initilize()
{
	SetupSignalCallbacks();

//	QueryPerformanceCounter((LARGE_INTEGER *)&g_TimeStart);
	
	// 	int CPUInfo[4];
	// 	__cpuid(CPUInfo, 1);
	// 	return (CPUInfo[1] >> 16) & 0x7F;

	// Retrieve system info
	g_SystemInfo.m_nHardwareThreads = glfwGetNumberOfProcessors();
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	FSystemFinalize
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void FSystem::Finalize()
{
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	FSystemGetInfo
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
const FSystemInfo* FSystem::GetInfo()
{
	return &g_SystemInfo;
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

F_STATICASSERT(sizeof(int32) == sizeof(volatile long));
F_STATICASSERT(sizeof(uint32) == sizeof(volatile long));

int32 FAtomicIncrement     		(int32& rDst)							{ return InterlockedIncrement((volatile long*)&rDst) - 1; }
int32 FAtomicDecrement     		(int32& rDst)							{ return InterlockedDecrement((volatile long*)&rDst) + 1; }
int32 FAtomicAdd           		(int32& rDst, int32 Add)				{ return InterlockedExchangeAdd((volatile long*)&rDst,  Add); }
int32 FAtomicSub           		(int32& rDst, int32 Sub)				{ return InterlockedExchangeAdd((volatile long*)&rDst, -(int32)Sub); }
int32 FAtomicExchange      		(int32& rDst, int32 Val)				{ return InterlockedExchange((volatile long*)&rDst, Val); }
int32 FAtomicCompareExchange	(int32& rDst, int32 Cmp, int32 Val)		{ return InterlockedCompareExchange((volatile long*)&rDst, Val, Cmp); }

uint32 FAtomicIncrement     	(uint32& rDst)							{ return InterlockedIncrement((volatile long*)&rDst) - 1; }
uint32 FAtomicDecrement     	(uint32& rDst)							{ return InterlockedDecrement((volatile long*)&rDst) + 1; }
uint32 FAtomicAdd           	(uint32& rDst, uint32 Add)				{ return InterlockedExchangeAdd((volatile long*)&rDst,  Add); }
uint32 FAtomicSub           	(uint32& rDst, uint32 Sub)				{ return InterlockedExchangeAdd((volatile long*)&rDst, -(int32)Sub); }
uint32 FAtomicExchange      	(uint32& rDst, uint32 Val)				{ return InterlockedExchange((volatile long*)&rDst, Val); }
uint32 FAtomicCompareExchange	(uint32& rDst, uint32 Cmp, uint32 Val)	{ return InterlockedCompareExchange((volatile long*)&rDst, Val, Cmp); }

void* FAtomicExchange			(void*& rDst, void* Val)				{ return InterlockedExchangePointer((volatile PVOID*)&rDst, Val); }
void* FAtomicCompareExchange	(void*& rDst, void* Cmp, void* Val)		{ return InterlockedCompareExchangePointer((volatile PVOID*)&rDst, Val, Cmp); }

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

	// Retrieve system info
	g_SystemInfo.m_ExePath = FFilePath(Args[0]).GetPath();

	return main(Args.GetSize(), ArgsPtr.GetPtr());
}

#endif
