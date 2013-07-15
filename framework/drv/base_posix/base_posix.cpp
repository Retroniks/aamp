// ----------------------------------------------------------------
// File: sys_posix.cpp
// Note: All POSIX system code goes here
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#if defined F_PLATFORM_LINUX || defined F_PLATFORM_OSX

#include <unistd.h>
#include <cstdio>
#include <cstdlib>
#include <dirent.h>
#include <sys/stat.h>
#include <sys/signal.h>

#include <framework/base/signal.h>
#include <framework/base/system.h>
#include <framework/base/adt/path.h>
#include <framework/base/io/filesystem.h>

FSignal0 g_AbortSignal;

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

// ----------------------------------------------------------------
// Function:	FTraverseDirectory
// Description: N/A
// ----------------------------------------------------------------
bool FTraverseDirectory(const FPath& Directory, bool bRecursive, FFileSystemWalker* pCallback)
{
	DIR* pDir;
	struct stat Info;
	struct dirent* pEntry;

	FString Path;
	FString StatPath;

	if (Directory.IsEmpty())
		Path = "./";
	else
		Path = Directory.GetDirectories();

	pDir = opendir(Path.GetPtr());

	if (pDir == nullptr)
		return false;

	while ((pEntry = readdir(pDir)) != nullptr)
	{
		if (pEntry->d_name[0] == '.')
			continue;

		StatPath.Clear();
		StatPath += Path;
		StatPath += pEntry->d_name;

		stat(StatPath.GetPtr(), &Info);

		if (S_ISDIR(Info.st_mode))
		{
			pCallback->OnEnterDirectory(Directory, pEntry->d_name);

			if (bRecursive)
			{
				FString SubDirectory;
				SubDirectory += pEntry->d_name;
				SubDirectory += "/";

				FPath NewDirectory = Directory;
				NewDirectory.Concatenate(SubDirectory);

				FTraverseDirectory(NewDirectory, true, pCallback);
			}

			pCallback->OnLeaveDirectory();
		}
		else
			pCallback->OnWalkFile(Directory, pEntry->d_name);
	}

	closedir(pDir);

	return true;
}

// ----------------------------------------------------------------
// Function:	FFileCopy
// Description: N/A
// ----------------------------------------------------------------
bool FFileCopy(const FString& SourceFile, const FString& DestinationFile)
{
	// Ugly but I didn't have any time looking for an API function
	FString cmd = "cp ";
	cmd += SourceFile;
	cmd += " ";
	cmd += DestinationFile;

	return system(cmd.GetPtr()) == 0;
}

// ----------------------------------------------------------------
// Function:	FCreateDirectory
// Description: N/A
// ----------------------------------------------------------------
bool FCreateDirectory(const FString& Directory)
{
	// Ugly but I didn't have any time looking for an API function
	FString cmd = "mkdir ";
	cmd += Directory;

	return system(cmd.GetPtr()) == 0;
}

// ----------------------------------------------------------------
// Function:	FSetCurrentDirectory
// Description: N/A
// ----------------------------------------------------------------
void FSetCurrentDirectory(const FString& Directory)
{
	// Ugly but I didn't have any time looking for an API function
	FString cmd = "chdir ";
	cmd += Directory;

	int ret = system(cmd.GetPtr());
}

// ----------------------------------------------------------------
// Function:	FileTouch
// Description: N/A
// ----------------------------------------------------------------
void FFileSystem::FileTouch(const FString& Filename)
{
	utime(Filename.GetPtr(), NULL);
}

// ----------------------------------------------------------------
// Function:	Trace
// Description: N/A
// ----------------------------------------------------------------
void FSystem::Trace(const char* pMsg)
{
	printf("%s", pMsg);
}

// ----------------------------------------------------------------
// Function:	FSystemInitilize
// Description: N/A
// ----------------------------------------------------------------
void FSystemInitilize()
{
//	QueryPerformanceCounter((LARGE_INTEGER *)&g_TimeStart);
}

// ----------------------------------------------------------------
// Function:	FSystemFinalize
// Description: N/A
// ----------------------------------------------------------------
void FSystemFinalize()
{
}

#endif
