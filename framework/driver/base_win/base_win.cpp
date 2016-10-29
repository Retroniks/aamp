// ----------------------------------------------------------------
// File: sys_win.cpp
// Note: All windows specific code goes here
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#ifdef F_PLATFORM_WINDOWS

#include <stdio.h>
#include <stdlib.h>

#include <framework/base/memory/memory.h>
#include <framework/base/system/system.h>
#include <framework/base/system/filesystem.h>
#include <framework/base/container/path.h>

// Feel the pain of including windows.h, ARGH
#define WIN32_LEAN_AND_MEAN
#define WIN32_EXTRA_LEAN
#define VC_EXTRA_LEAN
#include <signal.h>
#include <windows.h>
#include <dbghelp.h>
#include <Psapi.h>
#undef Yield
#undef CopyFile
#undef CreateDirectory
#undef GetCurrentDirectory
#include "win_cpuusage.h"

static void SetupSignalCallbacks();

// ----------------------------------------------------------------
// Function:	SignalCallback_Break
// Description: N/A
// ----------------------------------------------------------------
static void SignalCallback_Break(int)
{
	// Reset
	SetupSignalCallbacks();

	// Signal
	FSystem::GetInstance().BroadcastMessage(F_SYSTEM_MSG_BREAK);
}

// ----------------------------------------------------------------
// Function:	SetupSignalCallbacks
// Description: N/A
// ----------------------------------------------------------------
static void SetupSignalCallbacks()
{
	signal(SIGINT, SignalCallback_Break);
	signal(SIGBREAK, SignalCallback_Break);
}

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

// ----------------------------------------------------------------
// Function:	PlatformInitialize3
// Description: N/A
// ----------------------------------------------------------------
void FSystem::PlatformInitialize3()
{
	SetupSignalCallbacks();
}

// ----------------------------------------------------------------
// Function:	PlatformFinalize2
// Description: N/A
// ----------------------------------------------------------------
void FSystem::PlatformFinalize2()
{
}

// ----------------------------------------------------------------
// Function:	Trace
// Description: N/A
// ----------------------------------------------------------------
void FSystem::Trace(const char* pMsg)
{
	fputs(pMsg, stdout);
	OutputDebugStringA(pMsg);
}

#if !defined F_PLATFORM_SDL
// ----------------------------------------------------------------
// Function:	SetClipboardText
// Description: N/A
// ----------------------------------------------------------------
void FSystem::SetClipboardText(const FString& Text)
{
	HWND hWnd = GetTopWindow(GetDesktopWindow());
	if (OpenClipboard(hWnd))
	{
		EmptyClipboard();
		HGLOBAL hClipBuffer = GlobalAlloc(GMEM_DDESHARE, Text.GetLength() + 1);
		if (hClipBuffer)
		{
			char* pBuffer = (char*)GlobalLock(hClipBuffer);
			F_ASSERT(pBuffer != NULL);
			strcpy(pBuffer, Text.GetPtr());
			GlobalUnlock(hClipBuffer);
			SetClipboardData(CF_TEXT, hClipBuffer);
			CloseClipboard();
		}
	}
}

// ----------------------------------------------------------------
// Function:	GetClipboardText
// Description: N/A
// ----------------------------------------------------------------
FString FSystem::GetClipboardText()
{
	FString Text;

	HWND hWnd = GetTopWindow(GetDesktopWindow());
	if (OpenClipboard(hWnd))
	{
		HANDLE hData = GetClipboardData(CF_TEXT);
		Text = (const char*)GlobalLock(hData);
		GlobalUnlock(hData);
		CloseClipboard();
	}

	return Text;
}
#endif

// ----------------------------------------------------------------
// Function:	CaptureStackTrace
// Description: N/A
// ----------------------------------------------------------------
FStackTrace FSystem::StackTraceCapture()
{
	HANDLE Process = GetCurrentProcess();
	SymInitialize(Process, NULL, TRUE);

	FStackTrace StackTrace;
	const int MaxNameLength = sizeof(StackTrace.m_pFrames[0].m_Name);

	void* pStack[16];
	uint16 nFrames = CaptureStackBackTrace(2, 16, pStack, NULL);
	SYMBOL_INFO* pSymbol = (SYMBOL_INFO*)malloc(sizeof(SYMBOL_INFO) + MaxNameLength * sizeof(char));
	F_ASSERT(pSymbol != nullptr);
	pSymbol->MaxNameLen = MaxNameLength - 1;
	pSymbol->SizeOfStruct = sizeof(SYMBOL_INFO);

	StackTrace.m_nFrames = nFrames;
	StackTrace.m_pFrames = (FStackTrace::LFrame*)malloc(sizeof(FStackTrace::LFrame) * nFrames);
	F_ASSERT(StackTrace.m_pFrames != nullptr);

	for (int i = 0; i < nFrames; i++)
	{
		FStackTrace::LFrame& rFrame = StackTrace.m_pFrames[i];

		SymFromAddr(Process, (DWORD64)(pStack[i]), 0, pSymbol);
		FMemory::Copy(rFrame.m_Name, pSymbol->Name, pSymbol->NameLen);
		rFrame.m_Name[pSymbol->NameLen] = 0;
	}

	free(pSymbol);

	return StackTrace;
}

// ----------------------------------------------------------------
// Function:	FreeStackTrace
// Description: N/A
// ----------------------------------------------------------------
void FSystem::StackTraceFree(FStackTrace& StackTrace)
{
	free(StackTrace.m_pFrames);
	StackTrace.m_pFrames = nullptr;
	StackTrace.m_nFrames = 0;
}

// ----------------------------------------------------------------
// Function:	GetProcessInfo
// Description: N/A
// ----------------------------------------------------------------
FProcessInfo FSystem::GetProcessInfo()
{
	FProcessInfo ProcessInfo;

	// Retrieve CPU usage
	static FCPUUsage CPUUsage;
	ProcessInfo.m_CPUUsage = CPUUsage.GetUsage();

	// Retrieve memory usage
	PROCESS_MEMORY_COUNTERS ProcessMemoryCounters;
	if (GetProcessMemoryInfo(GetCurrentProcess(), &ProcessMemoryCounters, sizeof(PROCESS_MEMORY_COUNTERS)))
		ProcessInfo.m_MemoryUsageKB = int(ProcessMemoryCounters.WorkingSetSize / 1024);

	return ProcessInfo;
}

// ----------------------------------------------------------------
// Function:	IsDebuggerPresent
// Description: N/A
// ----------------------------------------------------------------
bool FSystem::IsDebuggerPresent()
{
	return ::IsDebuggerPresent() != 0;
}

//// ----------------------------------------------------------------
//// Function:	OS_Sleep
//// Description: N/A
//// ----------------------------------------------------------------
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

//// ----------------------------------------------------------------
//// Function:	OS_GetTime32
//// Description: N/A
//// ----------------------------------------------------------------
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
//// ----------------------------------------------------------------
//// Function:	OS_GetTime64
//// Description: N/A
//// ----------------------------------------------------------------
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
// ----------------------------------------------------------------
// Function:	Mutex_Create
// Description: N/A
// ----------------------------------------------------------------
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

// ----------------------------------------------------------------
// Function:	Mutex_Destroy
// Description: N/A
// ----------------------------------------------------------------
void Mutex_Destroy(MutexT hMutex)
{
	F_ASSERT(hMutex != SYS_MUTEX_INVALID);

	DeleteCriticalSection((CRITICAL_SECTION *)hMutex);
	free((void*)hMutex);
}

// ----------------------------------------------------------------
// Function:	Mutex_Lock
// Description: N/A
// ----------------------------------------------------------------
void Mutex_Lock(MutexT hMutex)
{
	F_ASSERT(hMutex != SYS_MUTEX_INVALID);
	EnterCriticalSection((CRITICAL_SECTION *)hMutex);
}

// ----------------------------------------------------------------
// Function:	Mutex_Unlock
// Description: N/A
// ----------------------------------------------------------------
void Mutex_Unlock(MutexT hMutex)
{
	F_ASSERT(hMutex != SYS_MUTEX_INVALID);
	LeaveCriticalSection((CRITICAL_SECTION *)hMutex);
}
*/

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

// ----------------------------------------------------------------
// Function:	Walk
// Description: N/A
// ----------------------------------------------------------------
bool FFileSystem::Walk(const FPath& PathPattern, bool bRecursive, FFileSystemWalker* pCallback)
{
	const FPath DirectoryPath = PathPattern.GetDirectories();
	FString Pattern = PathPattern.GetFilename();

	if (Pattern.IsEmpty())
		Pattern = "*.*";

	WIN32_FIND_DATA File;

	// Find files
	{
		const HANDLE hHandle = FindFirstFileA((DirectoryPath.GetString() + Pattern).GetPtr(), &File);

		if (hHandle != INVALID_HANDLE_VALUE) do
		{
			if (File.cFileName[0] == '.' || (File.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY))
				continue;

			pCallback->OnWalkFile(DirectoryPath, FPath::ConstructFilename(File.cFileName));
		}
		while (FindNextFileA(hHandle, &File));

		FindClose(hHandle);
	}

	// Find directories
	{
		const HANDLE hHandle = FindFirstFileA((DirectoryPath.GetString() + "*.").GetPtr(), &File);

		if (hHandle != INVALID_HANDLE_VALUE) do
		{
			if (File.cFileName[0] == '\0' || File.cFileName[0] == '.' || !(File.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY))
				continue;

			const FPath Directory = FPath::ConstructDirectory(File.cFileName);

			pCallback->OnEnterDirectory(DirectoryPath, Directory);

			if (bRecursive)
			{
				FPath NewPathPattern = DirectoryPath;
				NewPathPattern += Directory;
				NewPathPattern.SetFilename(Pattern);
				FFileSystem::Walk(NewPathPattern, true, pCallback);
			}

			pCallback->OnLeaveDirectory(DirectoryPath, Directory);
		}
		while (FindNextFileA(hHandle, &File));

		FindClose(hHandle);
	}

	return true;
}

// ----------------------------------------------------------------
// Function:	FileCopy
// Description: N/A
// ----------------------------------------------------------------
bool FFileSystem::FileCopy(const FString& SourceFile, const FString& DestinationFile)
{
	return CopyFileA(SourceFile.GetPtr(), DestinationFile.GetPtr(), false) != 0;
}

// ----------------------------------------------------------------
// Function:	DirectoryCreate
// Description: N/A
// ----------------------------------------------------------------
bool FFileSystem::DirectoryCreate(const FString& Directory)
{
	return CreateDirectoryA(Directory.GetPtr(), nullptr) != 0;
}

// ----------------------------------------------------------------
// Function:	DirectoryDelete
// Description: N/A
// ----------------------------------------------------------------
bool FFileSystem::DirectoryDelete(const FString& Directory)
{
	return RemoveDirectoryA(Directory.GetPtr()) != 0;
}

// ----------------------------------------------------------------
// Function:	DirectoryChange
// Description: N/A
// ----------------------------------------------------------------
void FFileSystem::DirectoryChange(const FString& Path)
{
	SetCurrentDirectoryA(Path.GetPtr());
}

// ----------------------------------------------------------------
// Function:	DirectoryGetCurrent
// Description: N/A
// ----------------------------------------------------------------
FString FFileSystem::DirectoryGetCurrent()
{
	char Buffer[256];
	GetCurrentDirectoryA(sizeof(Buffer), Buffer);
	return Buffer;
}

// ----------------------------------------------------------------
// Function:	DirectoryExists
// Description: N/A
// ----------------------------------------------------------------
bool FFileSystem::DirectoryExists(const FString& Path)
{
	DWORD dwAttrib = GetFileAttributes(Path.GetPtr());
	return (dwAttrib != INVALID_FILE_ATTRIBUTES) && (dwAttrib & FILE_ATTRIBUTE_DIRECTORY);
}

// ----------------------------------------------------------------
// Function:	FileTouch
// Description: N/A
// ----------------------------------------------------------------
void FFileSystem::FileTouch(const FString& File, bool bAllowCreate)
{
	HANDLE hFile;
	FILETIME FileTime;
	SYSTEMTIME SystemTime;

	hFile = CreateFile(
		File.GetPtr(),
		GENERIC_READ | GENERIC_WRITE,
		FILE_SHARE_WRITE | FILE_SHARE_READ | FILE_SHARE_DELETE,
		NULL,
		bAllowCreate ? OPEN_ALWAYS : OPEN_EXISTING,
		FILE_ATTRIBUTE_NORMAL,
		NULL);

	if (hFile != INVALID_HANDLE_VALUE)
	{
		GetSystemTime(&SystemTime);
		if (SystemTimeToFileTime(&SystemTime, &FileTime))
			SetFileTime(hFile, (LPFILETIME)NULL, (LPFILETIME)NULL, &FileTime);
		CloseHandle(hFile);
	}
}

// ----------------------------------------------------------------
// Function:	FileTime
// Description: N/A
// ----------------------------------------------------------------
uint64 FFileSystem::FileTime(const FString& File, LTime Time)
{
	HANDLE hFile = CreateFile(File.GetPtr(), GENERIC_READ, FILE_SHARE_READ, NULL, OPEN_EXISTING, 0, NULL);
	if (hFile != INVALID_HANDLE_VALUE)
	{
		FILETIME CreatedTime;
		FILETIME ModifiedTime;

		GetFileTime(hFile, &CreatedTime, nullptr, &ModifiedTime);
		CloseHandle(hFile);

		if (Time == LTime::CREATED)
			return ((uint64)CreatedTime.dwHighDateTime << 32) | (uint64)CreatedTime.dwLowDateTime;
		else
			return ((uint64)ModifiedTime.dwHighDateTime << 32) | (uint64)ModifiedTime.dwLowDateTime;
	}

	return 0;
}

// ----------------------------------------------------------------
// Function:	FileTimeLocal
// Description: N/A
// ----------------------------------------------------------------
FString FFileSystem::FileTimeLocal(const FString& File, LTime Time)
{
	HANDLE hFile = CreateFile(File.GetPtr(), GENERIC_READ, FILE_SHARE_READ, NULL, OPEN_EXISTING, 0, NULL);
	if (hFile != INVALID_HANDLE_VALUE)
	{
		FILETIME CreatedTime;
		FILETIME ModifiedTime;
		SYSTEMTIME SystemTime;

		GetFileTime(hFile, &CreatedTime, nullptr, &ModifiedTime);
		CloseHandle(hFile);

		if (Time == LTime::CREATED)
			FileTimeToSystemTime(&CreatedTime, &SystemTime);
		else
			FileTimeToSystemTime(&ModifiedTime, &SystemTime);

		return FStringFormat("%.4i-%.2i-%.2i", SystemTime.wYear, SystemTime.wMonth, SystemTime.wDay);
	}

	return "";
}

// ----------------------------------------------------------------
// Function:	EnumerateDrives
// Description: N/A
// ----------------------------------------------------------------
FArray<FString> FFileSystem::EnumerateDrives()
{
	FArray<FString> Drives;

	DWORD Mask = GetLogicalDrives();
	for (char Drive = 'A'; Drive <= 'Z'; Drive++, Mask >>= 1)
	{
		if (Mask & 1)
			Drives.PushBack(FStringFormat("%c:/", Drive));
	}

	return Drives;
}

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

F_ASSERT_STATIC(sizeof(int32) == sizeof(volatile long));
F_ASSERT_STATIC(sizeof(uint32) == sizeof(volatile long));

/*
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
*/

// ----------------------------------------------------------------
// Function:	WinMain
// Description: N/A
// ----------------------------------------------------------------
int WINAPI WinMain(__in HINSTANCE hInstance, __in_opt HINSTANCE hPrevInstance, __in LPSTR lpCmdLine, __in int nShowCmd)
{
	extern int main(int nArgs, const char** ppArgs);
	return main(__argc, (const char**)__argv);
}

#endif
