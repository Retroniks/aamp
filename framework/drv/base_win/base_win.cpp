// ----------------------------------------------------------------
// File: sys_win.cpp
// Note: All windows specific code goes here
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#ifdef F_PLATFORM_WINDOWS

#include <cstdio>
#include <cstdlib>

#include <framework/base/libc.h>
#include <framework/base/adt/path.h>
#include <framework/base/sys/sys.h>
#include <framework/base/io/filesystem.h>

// Feel the pain of including windows.h, ARGH
#define WIN32_LEAN_AND_MEAN
#define WIN32_EXTRA_LEAN
#define VC_EXTRA_LEAN
#include <signal.h>
#include <windows.h>
#include <dbghelp.h>
#undef Yield
#undef CopyFile
#undef CreateDirectory
#undef GetCurrentDirectory

int main(int nArgs, char** ppArgs);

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

// ----------------------------------------------------------------
// Function:	Trace
// Description: N/A
// ----------------------------------------------------------------
void FSystem::Trace(const char* pMsg)
{
	printf(pMsg);
	OutputDebugStringA(pMsg);
}

// ----------------------------------------------------------------
// Function:	ClipboardSetText
// Description: N/A
// ----------------------------------------------------------------
void FSystem::ClipboardSetText(const FString& Text)
{
	HWND hWnd = GetTopWindow(GetDesktopWindow());
	if (OpenClipboard(hWnd))
	{
		EmptyClipboard();
		HGLOBAL hClipBuffer = GlobalAlloc(GMEM_DDESHARE, Text.GetLength() + 1);
		if (hClipBuffer)
		{
			char* pBuffer = (char*)GlobalLock(hClipBuffer);
			strcpy(pBuffer, Text.GetPtr());
			GlobalUnlock(hClipBuffer);
			SetClipboardData(CF_TEXT, hClipBuffer);
			CloseClipboard();
		}
	}
}

// ----------------------------------------------------------------
// Function:	ClipboardGetText
// Description: N/A
// ----------------------------------------------------------------
FString FSystem::ClipboardGetText()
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

// ----------------------------------------------------------------
// Function:	CaptureStackTrace
// Description: N/A
// ----------------------------------------------------------------
FStackTrace FSystem::StackTraceCapture()
{
	HANDLE Process = GetCurrentProcess();
	SymInitialize(Process, NULL, TRUE);

	FStackTrace StackTrace;
	const int MaxNameLength = sizeof StackTrace.m_pFrames[0].m_Name;

	void* pStack[16];
	uint16 nFrames = CaptureStackBackTrace(2, 16, pStack, NULL);
	SYMBOL_INFO* pSymbol = (SYMBOL_INFO*)malloc(sizeof SYMBOL_INFO + MaxNameLength * sizeof(char));
	pSymbol->MaxNameLen = MaxNameLength - 1;
	pSymbol->SizeOfStruct = sizeof SYMBOL_INFO;

	StackTrace.m_nFrames = nFrames;
	StackTrace.m_pFrames = (FStackTrace::LFrame*)malloc(sizeof FStackTrace::LFrame * nFrames);

	for (int i = 0; i < nFrames; i++)
	{
		FStackTrace::LFrame& rFrame = StackTrace.m_pFrames[i];

		SymFromAddr(Process, (DWORD64)(pStack[i]), 0, pSymbol);
		FMemCopy(rFrame.m_Name, pSymbol->Name, pSymbol->NameLen);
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
// Function:	PlatformInitialize2
// Description: N/A
// ----------------------------------------------------------------
void FSystem::PlatformInitialize2()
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
// Function:	Traverse
// Description: N/A
// ----------------------------------------------------------------
bool FFileSystem::Traverse(const FPath& PathPattern, bool bRecursive, FTraverseCallback* pCallback)
{
	FPath Path = PathPattern.GetDirectories();
	FString Pattern = PathPattern.GetFilename();

	if (Pattern.IsEmpty())
		Pattern = "*.*";

	WIN32_FIND_DATA File;

	// Find files
	{
		HANDLE hHandle = FindFirstFileA((Path.GetString() + Pattern).GetPtr(), &File);

		if (hHandle != INVALID_HANDLE_VALUE) do
		{
			if (File.cFileName[0] == '.' || (File.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY))
				continue;

			pCallback->OnTraverseFile(Path, File.cFileName);
		}
		while (FindNextFileA(hHandle, &File));

		FindClose(hHandle);
	}

	// Find directories
	{
		HANDLE hHandle = FindFirstFileA((Path.GetString() + "*.").GetPtr(), &File);

		if (hHandle != INVALID_HANDLE_VALUE) do
		{
			if (File.cFileName[0] == '.' || !(File.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY))
				continue;

			pCallback->OnTraverseDirectory(Path, File.cFileName);

			FPath SubDirectory = FPath::DirectoryConstruct(File.cFileName);
			FPath NewPathPattern = Path + SubDirectory;
			NewPathPattern.SetFilename(Pattern);

			if (bRecursive)
				FFileSystem::Traverse(NewPathPattern, true, pCallback);

			pCallback->OnLeaveDirectory();
		}
		while (FindNextFileA(hHandle, &File));

		FindClose(hHandle);
	}

	return true;
}

// ----------------------------------------------------------------
// Function:	CopyFile
// Description: N/A
// ----------------------------------------------------------------
bool FFileSystem::CopyFile(const FString& SourceFile, const FString& DestFile)
{
	return CopyFileA(SourceFile.GetPtr(), DestFile.GetPtr(), false) != 0;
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
// Function:	DirectoryChange
// Description: N/A
// ----------------------------------------------------------------
void FFileSystem::DirectoryChange(const FString& Path)
{
	SetCurrentDirectoryA(Path.GetPtr());
}

// ----------------------------------------------------------------
// Function:	GetCurrentDirectory
// Description: N/A
// ----------------------------------------------------------------
FString FFileSystem::GetCurrentDirectory()
{
	char Buffer[256];
	GetCurrentDirectoryA(sizeof(Buffer), Buffer);
	return Buffer;
}

// ----------------------------------------------------------------
// Function:	Touch
// Description: N/A
// ----------------------------------------------------------------
void FFileSystem::Touch(const FString& Filename)
{
	HANDLE handle;
	FILETIME ft;
	SYSTEMTIME st;

	handle = CreateFile(
		Filename.GetPtr(),
		GENERIC_READ | GENERIC_WRITE,
		FILE_SHARE_WRITE | FILE_SHARE_READ | FILE_SHARE_DELETE,
		NULL,
		OPEN_EXISTING,
		FILE_ATTRIBUTE_NORMAL,
		NULL);

	if(handle != INVALID_HANDLE_VALUE)
	{
		GetSystemTime(&st);
		SystemTimeToFileTime(&st, &ft);
		SetFileTime(handle, (LPFILETIME)NULL, (LPFILETIME)NULL, &ft);
		CloseHandle(handle);
	}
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
	FArrayInplace<FString, 8> Args(true);
	FArrayInplace<char*, 8, true> ArgsPtr(true);
	{
		FString ArgString = GetCommandLine();
		ArgString.Split(Args);
	}

	for (int i = 0; i < Args.GetLength(); i++)
		ArgsPtr.PushBack(Args[i].GetPtr());

	// Retrieve system info
	FSystemInfo* pSysInfo = const_cast<FSystemInfo*>(FSystem::GetInstance().GetInfo());
	pSysInfo->m_ExePath = FPath::FilenameConstruct(Args[0]).GetDirectories();

	return main(Args.GetLength(), ArgsPtr.GetPtr());
}

#endif
