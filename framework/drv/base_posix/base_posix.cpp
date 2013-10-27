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

#include <framework/base/libc.h>
#include <framework/base/adt/path.h>
#include <framework/base/sys/sys.h>
#include <framework/base/io/filesystem.h>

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
	signal(SIGHUP, SignalCallback_Break);
	signal(SIGINT, SignalCallback_Break);
	signal(SIGKILL, SignalCallback_Break);
}

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

// ----------------------------------------------------------------
// Function:	Trace
// Description: N/A
// ----------------------------------------------------------------
void FSystem::Trace(const char* pMsg)
{
	printf("%s", pMsg);
}

// ----------------------------------------------------------------
// Function:	ClipboardSetText
// Description: N/A
// ----------------------------------------------------------------
void FSystem::ClipboardSetText(const FString& Text)
{
}

// ----------------------------------------------------------------
// Function:	ClipboardGetText
// Description: N/A
// ----------------------------------------------------------------
FString FSystem::ClipboardGetText()
{
	return "";
}

// ----------------------------------------------------------------
// Function:	CaptureStackTrace
// Description: N/A
// ----------------------------------------------------------------
FStackTrace FSystem::StackTraceCapture()
{
	FStackTrace StackTrace;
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
// Function:	PlatformInitialize3
// Description: N/A
// ----------------------------------------------------------------
void FSystem::PlatformInitialize3()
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

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

// ----------------------------------------------------------------
// Function:	Walk
// Description: N/A
// ----------------------------------------------------------------
bool FFileSystem::Walk(const FPath& PathPattern, bool bRecursive, FFileSystemWalker* pCallback)
{
	/*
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
	*/
	FSystem::Trace(__FUNCTION__);
	F_BREAKPOINT;
	return false;
}

// ----------------------------------------------------------------
// Function:	FFileCopy
// Description: N/A
// ----------------------------------------------------------------
bool FFileSystem::FileCopy(const FString& SourceFile, const FString& DestinationFile)
{
	// Ugly but I didn't have any time looking for an API function
	FString cmd = "cp ";
	cmd += SourceFile;
	cmd += " ";
	cmd += DestinationFile;

	return system(cmd.GetPtr()) == 0;
}

// ----------------------------------------------------------------
// Function:	DirectoryCreate
// Description: N/A
// ----------------------------------------------------------------
bool FFileSystem::DirectoryCreate(const FString& Directory)
{
	// Ugly but I didn't have any time looking for an API function
	FString cmd = "mkdir ";
	cmd += Directory;

	return system(cmd.GetPtr()) == 0;
}

// ----------------------------------------------------------------
// Function:	DirectoryDelete
// Description: N/A
// ----------------------------------------------------------------
bool FFileSystem::DirectoryDelete(const FString& Directory)
{
	FSystem::Trace(__FUNCTION__);
	F_BREAKPOINT;
	return false;
}

// ----------------------------------------------------------------
// Function:	DirectoryChange
// Description: N/A
// ----------------------------------------------------------------
void FFileSystem::DirectoryChange(const FString& Path)
{
	// Ugly but I didn't have any time looking for an API function
	FString cmd = "chdir ";
	cmd += Path;

	int ret = system(cmd.GetPtr());
}

// ----------------------------------------------------------------
// Function:	DirectoryGetCurrent
// Description: N/A
// ----------------------------------------------------------------
FString FFileSystem::DirectoryGetCurrent()
{
	FSystem::Trace(__FUNCTION__);
	F_BREAKPOINT;
	return "";
}

// ----------------------------------------------------------------
// Function:	DirectoryExists
// Description: N/A
// ----------------------------------------------------------------
bool FFileSystem::DirectoryExists(const FString& Path)
{
	FSystem::Trace(__FUNCTION__);
	F_BREAKPOINT;
	return false;
}

// ----------------------------------------------------------------
// Function:	FileTouch
// Description: N/A
// ----------------------------------------------------------------
void FFileSystem::FileTouch(const FString& Filename, bool bAllowCreate)
{
	FSystem::Trace(__FUNCTION__);
	F_BREAKPOINT;
	//utime(Filename.GetPtr(), NULL);
}

// ----------------------------------------------------------------
// Function:	FileTimestamp
// Description: N/A
// ----------------------------------------------------------------
uint64 FFileSystem::FileTimestamp(const FString& File)
{
	FSystem::Trace(__FUNCTION__);
	F_BREAKPOINT;
	return 0;
}

#endif
