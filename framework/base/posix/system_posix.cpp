// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// File: system_posix.cpp
// Note: All POSIX system code goes here
//
// Copyright (C) Markus Buretorp
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

#if defined F_PLATFORM_LINUX || defined F_PLATFORM_OSX

#include <unistd.h>
#include <cstdio>
#include <cstdlib>
#include <dirent.h>
#include <sys/stat.h>
#include <sys/signal.h>

#include <framework/base/signal.h>
#include <framework/base/system.h>
#include <framework/base/filepath.h>

using namespace NFramework;

namespace NFramework
{
	CSignal0 g_AbortSignal;

	struct SSignalHandler
	{
		static void AbortSignalCallback(int)
		{
			g_AbortSignal();
			exit(1);
		}

		SSignalHandler()
		{
			signal(SIGHUP, AbortSignalCallback);
			signal(SIGINT, AbortSignalCallback);
			signal(SIGKILL, AbortSignalCallback);
		}
	} g_SignalHandler;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	FTraverseDirectory
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
bool NFramework::FTraverseDirectory(const CFilePath &Directory, bool bRecursive, CTraverseCallback *pCallback)
{
	DIR *pDir;
	struct stat Info;
	struct dirent *pEntry;

	CString Path;
	CString StatPath;

	if (Directory.IsEmpty())
		Path = "./";
	else
		Path = Directory.GetPath();

	pDir = opendir(Path.GetPtr());

	if (pDir == 0x0)
		return false;

	while ((pEntry = readdir(pDir)) != 0x0)
	{		
		if (pEntry->d_name[0] == '.')
			continue;

		StatPath.Clear();
		StatPath += Path;
		StatPath += pEntry->d_name;
	
		stat(StatPath.GetPtr(), &Info);

		if (S_ISDIR(Info.st_mode))
		{
			pCallback->OnDirectory(Directory, pEntry->d_name);

			if (bRecursive)
			{
				CString SubDirectory;
				SubDirectory += pEntry->d_name;
				SubDirectory += "/";

				CFilePath NewDirectory = Directory;
				NewDirectory.Concat(SubDirectory);

				FTraverseDirectory(NewDirectory, true, pCallback);
			}

			pCallback->OnLeaveDirectory();
		}
		else
			pCallback->OnFile(Directory, pEntry->d_name);
	}

	closedir(pDir);

	return false;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	FFileCopy
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
bool NFramework::FFileCopy(const CString &SourceFile, const CString &DestFile)
{
	// Ugly but I didn't have any time looking for an API function
	CString cmd = "cp ";
	cmd += SourceFile;
	cmd += " ";
	cmd += DestFile;

	return system(cmd.GetPtr()) == 0;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	FCreateDirectory
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
bool NFramework::FCreateDirectory(const CString &Directory)
{
	// Ugly but I didn't have any time looking for an API function
	CString cmd = "mkdir ";
	cmd += Directory;
	
	return system(cmd.GetPtr()) == 0;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	FSetCurrentDirectory
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void NFramework::FSetCurrentDirectory(const CString &Directory)
{
	// Ugly but I didn't have any time looking for an API function
	CString cmd = "chdir ";
	cmd += Directory;

	int ret = system(cmd.GetPtr());
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	FTraceMsg
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void NFramework::FTraceMsg(const char *pFmt, ...)
{
	const int BufferSize = 4096;
	static char pBuffer[BufferSize];

	FStringFormatPtr(pBuffer, BufferSize, &pFmt);

	printf("%s", pBuffer);
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	FSystemInitilize
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void NFramework::FSystemInitilize()
{
//	QueryPerformanceCounter((LARGE_INTEGER *)&g_TimeStart);
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	FSystemFinalize
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void NFramework::FSystemFinalize()
{
}

#endif
