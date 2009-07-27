// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// File: system_win.cpp
// Note: All windows specific code goes here
//
// Copyright (C) Markus Buretorp
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

#ifdef D_PLATFORM_WINDOWS

#include <cstdio>
#include <cstdlib>

#include <framework/base/libc.h>
#include <framework/base/signal.h>
#include <framework/base/system.h>
#include <framework/base/tracelog.h>
#include <framework/base/filepath.h>
#include <framework/base/fileutil.h>

// Feel the pain of including windows.h, ARGH
#define WIN32_LEAN_AND_MEAN
#define WIN32_EXTRA_LEAN
#define VC_EXTRA_LEAN
#include <signal.h>
#include <windows.h>
#undef FileCopy
#undef DirectoryCreate

using namespace NFramework;

int main(int nArgs, char **ppArgs);

namespace NFramework
{
//	int64 g_TimeStart;
	TSignal0 g_AbortSignal;

	struct SSignalHandler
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
	} SignalHandler;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	Traverse
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
bool CFileUtil::Traverse(const CFilePath &Directory, bool bRecursive, CTraverseCallback *pCallback)
{
	if (!Directory.IsPathOnly())
		return false;

	CString Path = Directory.GetString() + "*.*";

	WIN32_FIND_DATA File;
	HANDLE Handle = FindFirstFileA(Path.GetPtr(), &File);

	if (Handle != INVALID_HANDLE_VALUE)
	{
		do
		{
			if (File.cFileName[0] == '.')
				continue;

			if (File.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY)
			{
				pCallback->OnDirectory(Directory, File.cFileName);

				if (bRecursive)
				{
					CString SubDirectory;
					SubDirectory += File.cFileName;
					SubDirectory += "/";

					CFilePath NewDirectory = Directory;
					NewDirectory.Concat(SubDirectory);

					Traverse(NewDirectory, true, pCallback);
				}

				pCallback->OnLeaveDirectory();
			}
			else
				pCallback->OnFile(Directory, File.cFileName);
		}
		while (FindNextFileA(Handle, &File));

		return true;
	}

	return false;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	FileCopy
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
bool NFramework::CFileUtil::FileCopy(const CString &SourceFile, const CString &DestFile)
{
	return CopyFileA(SourceFile.GetPtr(), DestFile.GetPtr(), false) != 0;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	DirectoryCreate
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
bool NFramework::CFileUtil::DirectoryCreate(const CString &Directory)
{
	return CreateDirectoryA(Directory.GetPtr(), 0x0) != 0;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	DirectorySetCurrent
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void NFramework::CFileUtil::DirectorySetCurrent(const CString &Path)
{
	SetCurrentDirectoryA(Path.GetPtr());
}

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Name:		Sys_Initialize
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void NFramework::Sys_Initialize()
{
//	QueryPerformanceCounter((LARGE_INTEGER *)&g_TimeStart);
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Name:		Sys_Finalize
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void NFramework::Sys_Finalize()
{
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	OS_TraceMessage
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void NFramework::OS_TraceMessage(const char *pFmt, ...)
{
	const int BufferSize = 4096;
	static char pBuffer[BufferSize];

	StringFormatPtr(pBuffer, BufferSize, &pFmt);

	printf(pBuffer);
	OutputDebugStringA(pBuffer);

	CTraceLog::OnTrace(pBuffer);
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	CPU_GetNumProcessors
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
int NFramework::CPU_GetNumProcessors()
{
	// #ifdef D_COMPILER_CL
	// 	int CPUInfo[4];
	// 	__cpuid(CPUInfo, 1);
	// 	return (CPUInfo[1] >> 16) & 0x7F;
	// #else
	return 1;
	//#endif
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	OS_Sleep
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void NFramework::OS_Sleep(fp32 Seconds)
{
	DWORD t;

	if (Seconds <= 0.0f)
		t = 0;
	else if (Seconds < 0.001f)
		t = 1;
	else if (Seconds > 2147483647.0f)
		t = 2147483647;
	else
		t = (DWORD)(Seconds*1000.0 + 0.5);

	Sleep(t);
}

//// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
//// Function:	OS_GetTime32
//// Description: N/A
//// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
//fp32 NFramework::OS_GetTime32()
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
//fp64 NFramework::OS_GetTime64()
//{
//	int64 Time;
//	int64 Freq;
//
//	QueryPerformanceCounter((LARGE_INTEGER *)&Time);
//	QueryPerformanceFrequency((LARGE_INTEGER *)&Freq);
//
//	return fp64(Time - g_TimeStart) / Freq;
//}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	Thread_Create
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
ThreadT NFramework::Thread_Create(ThreadFunc pfnFunc, void *pData)
{
	F_BREAKPOINT();
	return 0;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	Thread_Destroy
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void NFramework::Thread_Destroy(ThreadT hThread)
{
	F_BREAKPOINT();
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	Thread_Wait
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void NFramework::Thread_Wait(ThreadT hThread)
{
	F_BREAKPOINT();
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	Thread_IsActive
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
bool NFramework::Thread_IsActive(ThreadT hThread)
{
	F_BREAKPOINT();
	return false;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	Thread_GetId
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
ThreadT NFramework::Thread_GetId()
{
	F_BREAKPOINT();
	return 0;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	Mutex_Create
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
MutexT NFramework::Mutex_Create()
{
	CRITICAL_SECTION *pCS;

	pCS = (CRITICAL_SECTION *)malloc( sizeof(CRITICAL_SECTION) );
	if (!pCS)
	{
		F_BREAKPOINT();
		return SYS_MUTEX_INVALID;
	}

	InitializeCriticalSection(pCS);

	return (MutexT)pCS;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	Mutex_Destroy
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void NFramework::Mutex_Destroy(MutexT hMutex)
{
	F_ASSERT(hMutex != SYS_MUTEX_INVALID);

	DeleteCriticalSection((CRITICAL_SECTION *)hMutex);
	free((void*)hMutex);
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	Mutex_Lock
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void NFramework::Mutex_Lock(MutexT hMutex)
{
	F_ASSERT(hMutex != SYS_MUTEX_INVALID);
	EnterCriticalSection((CRITICAL_SECTION *)hMutex);
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	Mutex_Unlock
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void NFramework::Mutex_Unlock(MutexT hMutex)
{
	F_ASSERT(hMutex != SYS_MUTEX_INVALID);
	LeaveCriticalSection((CRITICAL_SECTION *)hMutex);
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	WinMain
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
int __stdcall WinMain( __in HINSTANCE hInstance, __in_opt HINSTANCE hPrevInstance, __in_opt LPSTR lpCmdLine, __in int nShowCmd )
{
	return main(0, 0x0);
}

#endif
