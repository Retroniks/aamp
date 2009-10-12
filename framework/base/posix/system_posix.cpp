// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// File: system_posix.cpp
// Note: All POSIX system code goes here
//
// Copyright (C) Markus Buretorp
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

#if defined D_PLATFORM_LINUX || defined D_PLATFORM_OSX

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
// Function:	OS_TraverseDirectory
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
bool NFramework::OS_TraverseDirectory(const CFilePath &Directory, bool bRecursive, CTraverseCallback *pCallback)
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

				OS_TraverseDirectory(NewDirectory, true, pCallback);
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
// Function:	OS_FileCopy
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
bool NFramework::OS_FileCopy(const CString &SourceFile, const CString &DestFile)
{
	CString cmd = "cp ";
	cmd += SourceFile;
	cmd += " ";
	cmd += DestFile;
	
	system(cmd.GetPtr());

	return true;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	OS_CreateDirectory
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
bool NFramework::OS_CreateDirectory(const CString &Directory)
{
	CString cmd = "mkdir ";
	cmd += Directory;
	
	system(cmd.GetPtr());

	return true;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	OS_SetCurrentDirectory
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void NFramework::OS_SetCurrentDirectory(const CString &Directory)
{
	CString cmd = "chdir ";
	cmd += Directory;

	system(cmd.GetPtr());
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

	printf("%s", pBuffer);
}

#endif
