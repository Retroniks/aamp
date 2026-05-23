// ----------------------------------------------------------------
// File: sys_win.cpp
// Note: All windows specific code goes here
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#ifdef F_PLATFORM_WINDOWS

#include <cstdio>
#include <cstdlib>

#include <framework/base/memory/memory.h>
#include <framework/base/system/system.h>
#include <framework/base/system/filesystem.h>
#include <framework/base/container/path.h>

#include "windows_h_pre.h"
#include <Windows.h>
#include <DbgHelp.h>
#include <Psapi.h>
#include <signal.h>
#include "win_cpuusage.h"
#include "windows_h_post.h"

static void SetupSignalCallbacks();

// ----------------------------------------------------------------
// Function:	SignalCallback_Break
// Description:	N/A
// ----------------------------------------------------------------
static void SignalCallback_Break(int)
{
	// Reset
	SetupSignalCallbacks();

	// Signal
	FSystem::GetInstance().BroadcastMessage({ FSystemMessage::BREAK, {} });
}

// ----------------------------------------------------------------
// Function:	SetupSignalCallbacks
// Description:	N/A
// ----------------------------------------------------------------
static void SetupSignalCallbacks()
{
	signal(SIGINT, SignalCallback_Break);
	signal(SIGBREAK, SignalCallback_Break);
}

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

// ----------------------------------------------------------------
// Function:	PlatformInitialize3
// Description:	N/A
// ----------------------------------------------------------------
void FSystem::PlatformInitialize3()
{
	SetupSignalCallbacks();
}

// ----------------------------------------------------------------
// Function:	PlatformFinalize2
// Description:	N/A
// ----------------------------------------------------------------
void FSystem::PlatformFinalize2()
{
}

// ----------------------------------------------------------------
// Function:	Trace
// Description:	N/A
// ----------------------------------------------------------------
void FSystem::Trace(const char* pMessage)
{
	// Write to stdout
	std::fputs(pMessage, stdout);

	// Write to debug output
	OutputDebugStringA(pMessage);
}

// ----------------------------------------------------------------
// Function:	Trace
// Description:	N/A
// ----------------------------------------------------------------
void FSystem::Trace(const char* pMessage, int Length)
{
	// Write to stdout
	std::fwrite(pMessage, 1, Length, stdout);

	// Write to debug output
	OutputDebugStringA(pMessage);
}

// ----------------------------------------------------------------
// Function:	CaptureStackTrace
// Description:	N/A
// ----------------------------------------------------------------
FStackTrace FSystem::StackTraceCapture()
{
	HANDLE Process = GetCurrentProcess();
	SymInitialize(Process, NULL, TRUE);

	FStackTrace StackTrace;
	const int MaxNameLength = sizeof(StackTrace.m_pFrames[0].m_Name);

	void* pStack[16];
	uint16 nFrames = CaptureStackBackTrace(2, 16, pStack, NULL);
	SYMBOL_INFO* pSymbol = (SYMBOL_INFO*)std::malloc(sizeof(SYMBOL_INFO) + MaxNameLength * sizeof(char));
	F_ASSERT(pSymbol != nullptr);
	pSymbol->MaxNameLen = MaxNameLength - 1;
	pSymbol->SizeOfStruct = sizeof(SYMBOL_INFO);

	StackTrace.m_nFrames = nFrames;
	StackTrace.m_pFrames = (FStackTrace::LFrame*)std::malloc(sizeof(FStackTrace::LFrame) * nFrames);
	F_ASSERT(StackTrace.m_pFrames != nullptr);

	for (int i = 0; i < nFrames; i++)
	{
		FStackTrace::LFrame& rFrame = StackTrace.m_pFrames[i];

		SymFromAddr(Process, (DWORD64)(pStack[i]), 0, pSymbol);
		FMemory::Copy(rFrame.m_Name, pSymbol->Name, pSymbol->NameLen);
		rFrame.m_Name[pSymbol->NameLen] = 0;
	}

	std::free(pSymbol);

	return StackTrace;
}

// ----------------------------------------------------------------
// Function:	FreeStackTrace
// Description:	N/A
// ----------------------------------------------------------------
void FSystem::StackTraceFree(FStackTrace& StackTrace)
{
	free(StackTrace.m_pFrames);
	StackTrace.m_pFrames = nullptr;
	StackTrace.m_nFrames = 0;
}

// ----------------------------------------------------------------
// Function:	GetProcessInfo
// Description:	N/A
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
// Function:	GetLocalTime
// Description:	N/A
// ----------------------------------------------------------------
void FSystem::GetLocalTime(int& rHour, int& rMin, int& rSec)
{
	const time_t t = time(nullptr);
	
	tm tinfo;
	localtime_s(&tinfo, &t);

	rHour = tinfo.tm_hour;
	rMin = tinfo.tm_min;
	rSec = tinfo.tm_sec;
}

// ----------------------------------------------------------------
// Function:	GetLocalDate
// Description:	N/A
// ----------------------------------------------------------------
void FSystem::GetLocalDate(int& rYear, int& rMonth, int& rDay)
{
	const time_t t = time(nullptr);
	
	tm tinfo;
	localtime_s(&tinfo, &t);

	rYear = tinfo.tm_year + 1900;
	rMonth = tinfo.tm_mon + 1;
	rDay = tinfo.tm_mday;
}

// ----------------------------------------------------------------
// Function:	IsDebuggerPresent
// Description:	N/A
// ----------------------------------------------------------------
bool FSystem::IsDebuggerPresent()
{
	return ::IsDebuggerPresent() != 0;
}

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

// ----------------------------------------------------------------
// Function:	Walk
// Description:	N/A
// ----------------------------------------------------------------
bool FFileSystem::Walk(const FPath& BasePath, const FString& Pattern, bool bRecursive, FFileSystemWalker* pCallback)
{
	F_ASSERT(BasePath.IsDirectoryPath());

	FPath PatternPath = FPath::ConstructAuto(Pattern);
	FPath PatternFilename = PatternPath.GetFilename();
	FPath FullPathAndPattern = BasePath + PatternPath;
	PatternPath.StripFilename();

	const FPath FullPath = FullPathAndPattern.GetDirectories();

	WIN32_FIND_DATA File;

	// Find files
	{
		if (FullPathAndPattern.IsDirectoryPath())
			FullPathAndPattern.SetFilename("*");

		const HANDLE hHandle = FindFirstFileA(FullPathAndPattern.GetPtr(), &File);

		if (hHandle != INVALID_HANDLE_VALUE) do
		{
			if (File.cFileName[0] == '.' || (File.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY))
				continue;

			const FPath FilePath = PatternPath + FPath::ConstructFilename(File.cFileName);
			pCallback->OnWalkFile(BasePath, FilePath);
		}
		while (FindNextFileA(hHandle, &File));

		FindClose(hHandle);
	}

	// Find directories
	{
		FullPathAndPattern.SetFilename("*.");

		const HANDLE hHandle = FindFirstFileA(FullPathAndPattern.GetPtr(), &File);

		if (hHandle != INVALID_HANDLE_VALUE) do
		{
			if (File.cFileName[0] == '\0' || File.cFileName[0] == '.' || !(File.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY))
				continue;

			const FPath DirectoryPath = PatternPath + FPath::ConstructDirectory(File.cFileName);

			pCallback->OnEnterDirectory(BasePath, DirectoryPath);

			if (bRecursive)
			{
				FPath NewPattern = DirectoryPath;
				NewPattern.SetFilename(PatternFilename);
				FFileSystem::Walk(BasePath, NewPattern, true, pCallback);
			}

			pCallback->OnLeaveDirectory(BasePath, DirectoryPath);
		}
		while (FindNextFileA(hHandle, &File));

		FindClose(hHandle);
	}

	return true;
}

// ----------------------------------------------------------------
// Function:	FileCopy
// Description:	N/A
// ----------------------------------------------------------------
bool FFileSystem::FileCopy(const FString& SourceFile, const FString& DestinationFile)
{
	return CopyFileA(SourceFile.GetPtr(), DestinationFile.GetPtr(), false) != 0;
}

// ----------------------------------------------------------------
// Function:	DirectoryCreate
// Description:	N/A
// ----------------------------------------------------------------
bool FFileSystem::DirectoryCreate(const FString& Directory)
{
	return CreateDirectoryA(Directory.GetPtr(), nullptr) != 0;
}

// ----------------------------------------------------------------
// Function:	DirectoryDelete
// Description:	N/A
// ----------------------------------------------------------------
bool FFileSystem::DirectoryDelete(const FString& Directory)
{
	return RemoveDirectoryA(Directory.GetPtr()) != 0;
}

// ----------------------------------------------------------------
// Function:	DirectoryChange
// Description:	N/A
// ----------------------------------------------------------------
bool FFileSystem::DirectoryChange(const FString& Path)
{
	return SetCurrentDirectoryA(Path.GetPtr()) != 0;
}

// ----------------------------------------------------------------
// Function:	DirectoryGetCurrent
// Description:	N/A
// ----------------------------------------------------------------
FPath FFileSystem::DirectoryGetCurrent()
{
	char aWorkingDirectory[MAX_PATH];
	GetCurrentDirectoryA(sizeof(aWorkingDirectory), aWorkingDirectory);
	return FPath::ConstructDirectory(aWorkingDirectory);
}

// ----------------------------------------------------------------
// Function:	DirectoryExists
// Description:	N/A
// ----------------------------------------------------------------
bool FFileSystem::DirectoryExists(const FString& Path)
{
	const DWORD dwAttrib = GetFileAttributes(Path.GetPtr());
	return (dwAttrib != INVALID_FILE_ATTRIBUTES) && (dwAttrib & FILE_ATTRIBUTE_DIRECTORY);
}

// ----------------------------------------------------------------
// Function:	FileTouch
// Description:	N/A
// ----------------------------------------------------------------
bool FFileSystem::FileTouch(const FString& File, bool bAllowCreate)
{
	HANDLE hFile = CreateFile(
		File.GetPtr(),
		GENERIC_READ | GENERIC_WRITE,
		FILE_SHARE_WRITE | FILE_SHARE_READ | FILE_SHARE_DELETE,
		NULL,
		bAllowCreate ? OPEN_ALWAYS : OPEN_EXISTING,
		FILE_ATTRIBUTE_NORMAL,
		NULL
	);

	if (hFile != INVALID_HANDLE_VALUE)
	{
		FILETIME FileTime;
		SYSTEMTIME SystemTime;

		GetSystemTime(&SystemTime);
		if (SystemTimeToFileTime(&SystemTime, &FileTime))
			SetFileTime(hFile, (LPFILETIME)NULL, (LPFILETIME)NULL, &FileTime);
		CloseHandle(hFile);

		return true;
	}

	return false;
}

// ----------------------------------------------------------------
// Function:	FileTime
// Description:	N/A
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
// Description:	N/A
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
// Description:	N/A
// ----------------------------------------------------------------
FArray<FPath> FFileSystem::EnumerateDrives()
{
	FArray<FPath> Drives;

	DWORD Mask = GetLogicalDrives();
	for (char Drive = 'A'; Drive <= 'Z'; Drive++, Mask >>= 1)
	{
		if (Mask & 1)
			Drives.PushBack(FPath::ConstructDirectory(FStringFormat("%c:/", Drive)));
	}

	return Drives;
}

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

// ----------------------------------------------------------------
// Function:	LogProcessStartupInfo
// Description:	N/A
// ----------------------------------------------------------------
F_NOINLINE static void LogProcessStartupInfo(const char* pCommandLine)
{
	TCHAR aWorkingDirectory[MAX_PATH]{};
	GetCurrentDirectory(MAX_PATH, aWorkingDirectory);

	FLog::Info("Process command line: '%s'", pCommandLine);
	FLog::Info("Process working directory: '%s'", aWorkingDirectory);
}

// ----------------------------------------------------------------
// Function:	WinMain
// Description:	N/A
// ----------------------------------------------------------------
int WINAPI WinMain(__in HINSTANCE /*hInstance*/, __in_opt HINSTANCE /*hPrevInstance*/, __in LPSTR lpCmdLine, __in int /*nShowCmd*/)
{
	LogProcessStartupInfo(lpCmdLine);

	extern int main(int nArgs, const char** ppArgs);
	return main(__argc, (const char**)__argv);
}

#endif
