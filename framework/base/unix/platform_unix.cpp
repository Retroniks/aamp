// ----------------------------------------------------------------
// File: platform_unix.cpp
// Note: All UNIX specific code goes here
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#ifdef PLATFORM_UNIX

#include <cstdio>
#include <cstdlib>
#include <dirent.h>
#include <sys/stat.h>
#include <sys/signal.h>

#include <framework/base/base.h>
#include <framework/base/signal.h>
#include <framework/base/filepath.h>
#include <framework/base/fileutil.h>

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
			signal(SIGHUP, AbortSignalCallback);
			signal(SIGINT, AbortSignalCallback);
			signal(SIGKILL, AbortSignalCallback);
		}
	} SignalHandler;
}

// ----------------------------------------------------------------
// Name:		Traverse
// Description: None
// ----------------------------------------------------------------
bool NFileUtil::Traverse(const CFilePath &Directory, const CString &Pattern, bool Recursive, CTraverseCallback *pCallback)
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

			if (Recursive)
			{
				CString SubDirectory;
				SubDirectory += pEntry->d_name;
				SubDirectory += "/";

				CFilePath NewDirectory = Directory;
				NewDirectory.Concat(SubDirectory);

				Traverse(NewDirectory, Pattern, true, pCallback);
			}

			pCallback->OnLeaveDirectory();
		}
		else
			pCallback->OnFile(Directory, pEntry->d_name);
	}

	closedir(pDir);

	return false;
}

// ----------------------------------------------------------------
// Name:		CopyFile
// Description: None
// ----------------------------------------------------------------
bool NFramework::NFileUtil::CopyFile(const CString &SourceFile, const CString &DestFile)
{
	CString cmd = "cp ";
	cmd += SourceFile;
	cmd += " ";
	cmd += DestFile;
	
	system(cmd.GetPointer());

	return true;
}

// ----------------------------------------------------------------
// Name:		CreateDirectory
// Description: None
// ----------------------------------------------------------------
bool NFramework::NFileUtil::CreateDirectory(const CString &Directory)
{
	CString cmd = "mkdir ";
	cmd += Directory;
	
	system(cmd.GetPointer());

	return true;
}

// ----------------------------------------------------------------
// Name:		DebugOutput
// Description: None
// ----------------------------------------------------------------
void NFramework::DebugOutput(const char *pStr)
{
	printf(pStr);
}

#endif
