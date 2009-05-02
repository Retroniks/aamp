// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// File: platform_unix.cpp
// Note: All UNIX specific code goes here
//
// Copyright (C) Markus Buretorp
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

#ifdef D_PLATFORM_UNIX

#include <cstdio>
#include <cstdlib>
#include <dirent.h>
#include <sys/stat.h>
#include <sys/signal.h>

#include <framework/base/signal.h>
#include <framework/base/system.h>
#include <framework/base/filepath.h>
#include <framework/base/fileutil.h>

using namespace NFramework;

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
			signal(SIGHUP, AbortSignalCallback);
			signal(SIGINT, AbortSignalCallback);
			signal(SIGKILL, AbortSignalCallback);
		}
	} SignalHandler;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	Traverse
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
bool NFileUtil::Traverse(const CFilePath &Directory, bool bRecursive, CTraverseCallback *pCallback)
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

	pDir = opendir(Path.GetPointer());

	if (pDir == 0x0)
		return false;

	while ((pEntry = readdir(pDir)) != 0x0)
	{		
		if (pEntry->d_name[0] == '.')
			continue;

		StatPath.Clear();
		StatPath += Path;
		StatPath += pEntry->d_name;
	
		stat(StatPath.GetPointer(), &Info);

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

				Traverse(NewDirectory, true, pCallback);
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
// Function:	FileCopy
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
bool NFramework::NFileUtil::FileCopy(const CString &SourceFile, const CString &DestFile)
{
	CString cmd = "cp ";
	cmd += SourceFile;
	cmd += " ";
	cmd += DestFile;
	
	system(cmd.GetPointer());

	return true;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	DirectoryCreate
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
bool NFramework::NFileUtil::DirectoryCreate(const CString &Directory)
{
	CString cmd = "mkdir ";
	cmd += Directory;
	
	system(cmd.GetPointer());

	return true;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	DirectorySetCurrent
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
bool NFramework::NFileUtil::DirectorySetCurrent(const CString &Path)
{
	CString cmd = "chdir ";
	cmd += Directory;

	system(cmd.GetPointer());

	return true;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	OS_TraceMessage
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void NFramework::OS_TraceMessage(const char *pFmt, ...)
{
	static int BufferSize = 4096;
	static char pBuffer[BufferSize];

	StringFormatPtr(pBuffer, BufferSize, &pFmt);

	printf(pBuffer);
}

#endif
