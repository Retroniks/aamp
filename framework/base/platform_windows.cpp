// ----------------------------------------------------------------
// File: platform_windows.cpp
// Note: All windows specific code goes here
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#ifdef PLATFORM_WINDOWS

#include <framework/base/file.h>

#define MAX_PATH 260
#define HANDLE void*
#define INVALID_HANDLE_VALUE ((HANDLE)(long*)-1)
#define FILE_ATTRIBUTE_DIRECTORY            0x00000010  

typedef char CHAR;
typedef unsigned long DWORD;

typedef struct _FILETIME
{
	DWORD dwLowDateTime;
	DWORD dwHighDateTime;
} FILETIME;

typedef struct _WIN32_FIND_DATAA {
	DWORD dwFileAttributes;
	FILETIME ftCreationTime;
	FILETIME ftLastAccessTime;
	FILETIME ftLastWriteTime;
	DWORD nFileSizeHigh;
	DWORD nFileSizeLow;
	DWORD dwReserved0;
	DWORD dwReserved1;
	CHAR   cFileName[ MAX_PATH ];
	CHAR   cAlternateFileName[ 14 ];
#ifdef _MAC
	DWORD dwFileType;
	DWORD dwCreatorType;
	WORD  wFinderFlags;
#endif
} WIN32_FIND_DATA;

extern "C" void __stdcall OutputDebugStringA(const char *);
extern "C" HANDLE __stdcall FindFirstFileA(__in const char* lpFileName, __out WIN32_FIND_DATA* lpFindFileData);
extern "C" HANDLE __stdcall FindNextFileA(__in HANDLE hFindFile, __out WIN32_FIND_DATA* lpFindFileData);

// ----------------------------------------------------------------
// Name:		Traverse
// Description: None
// ----------------------------------------------------------------
bool CFileTraverser::Traverse(const CFilePath &Directory, const CString &Pattern, bool Recursive)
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
				OnDirectory(Directory, File.cFileName);

				if (Recursive)
				{
					CString SubDirectory;
					SubDirectory += File.cFileName;
					SubDirectory += "/";

					CFilePath NewDirectory = Directory;
					NewDirectory.Concat(SubDirectory);

					Traverse(NewDirectory, Pattern, true);
				}
			}
			else
				OnFile(Directory, File.cFileName);
		}
		while (FindNextFileA(Handle, &File));

		return true;
	}
	return false;
}

// ----------------------------------------------------------------
// Name:		DebugOutput
// Description: None
// ----------------------------------------------------------------
void NFramework::DebugOutput(const char *pStr)
{
	OutputDebugStringA(pStr);
}

#endif
