// ----------------------------------------------------------------
// File: platform_windows.cpp
// Note: All windows specific code goes here
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#ifdef PLATFORM_WINDOWS

#include <cstdio>
#include <cstdlib>

#include <framework/base/filepath.h>
#include <framework/base/fileutil.h>
#include <framework/base/signal.h>

// Feel the pain of including windows.h, ARGH
#define WIN32_LEAN_AND_MEAN
#define WIN32_EXTRA_LEAN
#define VC_EXTRA_LEAN
#undef FW_ASSERT
#undef FW_BREAKPOINT
#include <signal.h>
#include <windows.h>
#undef CopyFile
#undef CreateDirectory

extern int main(int argc, char **argv);

using namespace NFramework;


namespace NFramework
{
	TSignal0 AbortSignal;

	struct SSignalHandler
	{
		static void AbortSignalCallback(int)
		{
			AbortSignal();
			exit(1);
		}

		SSignalHandler()
		{
			signal(SIGINT, AbortSignalCallback);
			signal(SIGBREAK, AbortSignalCallback);
		}
	} SignalHandler;
}

// ----------------------------------------------------------------
// Name:		Traverse
// Description: None
// ----------------------------------------------------------------
bool NFileUtil::Traverse(const CFilePath &Directory, const CString &Pattern, bool Recursive, CTraverseCallback *pCallback)
{
	if (!Directory.IsPathOnly())
		return false;

	CString Path = Directory.GetPath() + Pattern;

	WIN32_FIND_DATA File;
	HANDLE Handle = FindFirstFileA(Path.GetPointer(), &File);

	if (Handle != INVALID_HANDLE_VALUE)
	{
		do
		{
			if (File.cFileName[0] == '.')
				continue;

			if (File.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY)
			{
				pCallback->OnDirectory(Directory, File.cFileName);

				if (Recursive)
				{
					CString SubDirectory;
					SubDirectory += File.cFileName;
					SubDirectory += "/";

					CFilePath NewDirectory = Directory;
					NewDirectory.Concat(SubDirectory);

					Traverse(NewDirectory, Pattern, true, pCallback);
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

// ----------------------------------------------------------------
// Name:		CopyFile
// Description: None
// ----------------------------------------------------------------
bool NFramework::NFileUtil::CopyFile(const CString &SourceFile, const CString &DestFile)
{
	return CopyFileA(SourceFile.GetPointer(), DestFile.GetPointer(), false);
}

// ----------------------------------------------------------------
// Name:		CreateDirectory
// Description: None
// ----------------------------------------------------------------
bool NFramework::NFileUtil::CreateDirectory(const CString &Directory)
{
	return CreateDirectoryA(Directory.GetPointer(), 0x0);
}

// ----------------------------------------------------------------
// Name:		DebugOutput
// Description: None
// ----------------------------------------------------------------
void NFramework::DebugOutput(const char *pStr)
{
	printf(pStr);
	OutputDebugStringA(pStr);
}

// ----------------------------------------------------------------
// Name:		WinMain
// Description: None
// ----------------------------------------------------------------
int WinMain( __in HINSTANCE hInstance, __in_opt HINSTANCE hPrevInstance, __in_opt LPSTR lpCmdLine, __in int nShowCmd )
{
	main(0, 0x0);
}

#endif
