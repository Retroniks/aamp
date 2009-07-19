// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// File: platform_windows.cpp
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
#undef F_ASSERT
#undef F_BREAKPOINT
#include <signal.h>
#include <windows.h>
#undef FileCopy
#undef DirectoryCreate

using namespace NFramework;

int main(int nArgs, char **ppArgs);

namespace NFramework
{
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
// Function:	WinMain
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
int __stdcall WinMain( __in HINSTANCE hInstance, __in_opt HINSTANCE hPrevInstance, __in_opt LPSTR lpCmdLine, __in int nShowCmd )
{
	return main(0, 0x0);
}

#endif
