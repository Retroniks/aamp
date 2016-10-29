// ----------------------------------------------------------------
// File: sys_posix.cpp
// Note: All POSIX system code goes here
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#if defined F_PLATFORM_UNIX

#include <glob.h>
#include <stdio.h>
#include <stdlib.h>
#include <fcntl.h>
#include <utime.h>
#include <errno.h>
#include <unistd.h>
#include <dirent.h>
#include <sys/stat.h>
#include <sys/signal.h>

#include <framework/base/container/path.h>
#include <framework/base/system/system.h>
#include <framework/base/system/filesystem.h>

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
	signal(SIGTERM, SignalCallback_Break);
}

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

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

// ----------------------------------------------------------------
// Function:	Trace
// Description: N/A
// ----------------------------------------------------------------
void FSystem::Trace(const char* pMsg)
{
	fputs(pMsg, stdout);
}

#if !defined F_PLATFORM_SDL
// ----------------------------------------------------------------
// Function:	SetClipboardText
// Description: N/A
// ----------------------------------------------------------------
void FSystem::SetClipboardText(const FString& Text)
{
}

// ----------------------------------------------------------------
// Function:	GetClipboardText
// Description: N/A
// ----------------------------------------------------------------
FString FSystem::GetClipboardText()
{
	return "";
}
#endif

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
// Function:	GetProcessInfo
// Description: N/A
// ----------------------------------------------------------------
FProcessInfo FSystem::GetProcessInfo()
{
	FProcessInfo ProcessInfo;
	ProcessInfo.m_CPUUsage = 0;
	ProcessInfo.m_MemoryUsageKB = 0;

	return ProcessInfo;
}

// ----------------------------------------------------------------
// Function:	IsDebuggerPresent
// Description: N/A
// ----------------------------------------------------------------
bool FSystem::IsDebuggerPresent()
{
	return false;
}

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

// ----------------------------------------------------------------
// Function:	Walk
// Description: N/A
// ----------------------------------------------------------------
bool FFileSystem::Walk(const FPath& PathPattern, bool bRecursive, FFileSystemWalker* pCallback)
{
	FPath DirectoryPath = PathPattern.GetDirectories();
	FPath Pattern = PathPattern.GetFilename();

	if (Pattern.IsEmpty())
		Pattern.SetFilename("*");

	struct stat Stat;
	struct dirent* pEntry;

	// Walk files
	{
		glob_t GlobResult;
		glob(PathPattern.GetPtr(), GLOB_TILDE, 0, &GlobResult);

		for (int i = 0; i < GlobResult.gl_pathc; i++)
		{
			const char* pEntry = GlobResult.gl_pathv[i];

			stat(pEntry, &Stat);

			if (!S_ISDIR(Stat.st_mode))
			{
				FPath Filename = FPath::ConstructFilename(pEntry).GetFilename();
				pCallback->OnWalkFile(DirectoryPath, Filename);
			}
		}

		globfree(&GlobResult);
	}

	// Walk directories
	{
		DIR* hDir = opendir(DirectoryPath.IsEmpty() ? "." : DirectoryPath.GetPtr());
		if (hDir == nullptr)
			return false;

		FString StatPath;

		while ((pEntry = readdir(hDir)) != nullptr)
		{
			if (pEntry->d_name[0] == '.')
				continue;

			StatPath.Clear();
			StatPath += DirectoryPath;
			StatPath += pEntry->d_name;

			stat(StatPath.GetPtr(), &Stat);

			if (S_ISDIR(Stat.st_mode))
			{
				FPath Directory = FPath::ConstructDirectory(pEntry->d_name);

				pCallback->OnEnterDirectory(DirectoryPath, Directory);

				if (bRecursive)
				{
					FPath NewPathPattern = FPath::ConstructDirectory(StatPath);
					NewPathPattern.SetFilename(Pattern);
					FFileSystem::Walk(NewPathPattern, true, pCallback);
				}

				pCallback->OnLeaveDirectory(DirectoryPath, Directory);
			}
		}

		closedir(hDir);
	}

	return true;
}

// ----------------------------------------------------------------
// Function:	FFileCopy
// Description: N/A
// ----------------------------------------------------------------
bool FFileSystem::FileCopy(const FString& SourceFile, const FString& DestinationFile)
{
	// Open source file
    const int source = open(SourceFile.GetPtr(), O_RDONLY, 0);
    if (source == -1)
    	return false;

	// Open destination file
    const int dest = open(DestinationFile.GetPtr(), O_WRONLY | O_CREAT | O_TRUNC, 0777);
    if (dest == -1)
	{
		close(source);
    	return false;
	}

	// Copy
	int BUFFER_SIZE = 8192;
	char buf[BUFFER_SIZE];
	size_t size;

    while ((size = read(source, buf, BUFFER_SIZE)) > 0) {
        F_VERIFY( write(dest, buf, size) == size );
    }

	// Close
    close(source);
    close(dest);

    return true;
}

// ----------------------------------------------------------------
// Function:	DirectoryCreate
// Description: N/A
// ----------------------------------------------------------------
bool FFileSystem::DirectoryCreate(const FString& Directory)
{
	return mkdir(Directory.GetPtr(), 0777) == 0;
}

// ----------------------------------------------------------------
// Function:	DirectoryDelete
// Description: N/A
// ----------------------------------------------------------------
bool FFileSystem::DirectoryDelete(const FString& Directory)
{
	return rmdir(Directory.GetPtr()) == 0;
}

// ----------------------------------------------------------------
// Function:	DirectoryChange
// Description: N/A
// ----------------------------------------------------------------
void FFileSystem::DirectoryChange(const FString& Path)
{
	F_VERIFY( chdir(Path.GetPtr()) == 0 );
}

// ----------------------------------------------------------------
// Function:	DirectoryGetCurrent
// Description: N/A
// ----------------------------------------------------------------
FString FFileSystem::DirectoryGetCurrent()
{
	char cwd[1024];
	F_VERIFY( getcwd(cwd, sizeof(cwd)) != nullptr );
	return FString(cwd);
}

// ----------------------------------------------------------------
// Function:	DirectoryExists
// Description: N/A
// ----------------------------------------------------------------
bool FFileSystem::DirectoryExists(const FString& Path)
{
	struct stat s;
	return stat(Path.GetPtr(), &s) == 0 && S_ISDIR(s.st_mode);
}

// ----------------------------------------------------------------
// Function:	FileTouch
// Description: N/A
// ----------------------------------------------------------------
void FFileSystem::FileTouch(const FString& File, bool bAllowCreate)
{
	int ErrorCode = utime(File.GetPtr(), NULL);
	if (ErrorCode == -1 && errno == ENOENT && bAllowCreate)
		fclose(fopen(File.GetPtr(), "w"));
}

// ----------------------------------------------------------------
// Function:	FileTime
// Description: N/A
// ----------------------------------------------------------------
uint64 FFileSystem::FileTime(const FString& File, LTime Time)
{
	struct stat s;
	if (stat(File.GetPtr(), &s) == 0)
		return Time == LTime::CREATED ? s.st_ctime : s.st_mtime;

	return 0;
}

// ----------------------------------------------------------------
// Function:	FileTimeLocal
// Description: N/A
// ----------------------------------------------------------------
FString FFileSystem::FileTimeLocal(const FString& File, LTime Time)
{
	struct stat s;
	if (stat(File.GetPtr(), &s) == 0)
	{
		const time_t time = Time == LTime::CREATED ? s.st_ctime : s.st_mtime;

		char aBuffer[80];
		struct tm lt;
		localtime_r(&time, &lt);
		strftime(aBuffer, sizeof(aBuffer), "%F %X", &lt);

		return aBuffer;
	}

	return 0;
}

// ----------------------------------------------------------------
// Function:	EnumerateDrives
// Description: N/A
// ----------------------------------------------------------------
FArray<FString> FFileSystem::EnumerateDrives()
{
	return FArray<FString>(1, "/");
}

#endif
