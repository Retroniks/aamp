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

int32 FAtomicIncrement    	 	(atomic_int32& rDst)							{ return __sync_fetch_and_add(&rDst, 1); }
int32 FAtomicDecrement    	 	(atomic_int32& rDst)							{ return __sync_fetch_and_sub(&rDst, 1); }
int32 FAtomicAdd          	 	(atomic_int32& rDst, uint32 Add)				{ return __sync_fetch_and_add(&rDst, Add); }
int32 FAtomicSub          	 	(atomic_int32& rDst, uint32 Sub)				{ return __sync_fetch_and_sub(&rDst, Sub); }
int32 FAtomicExchange     	 	(atomic_int32& rDst, uint32 Val)				{ return __sync_lock_test_and_set(&rDst, 0); }
int32 FAtomicCompareExchange	(atomic_int32& rDst, uint32 Cmp, uint32 Val)	{ return __sync_val_compare_and_swap(&rDst, Cmp, Val); }

uint32 FAtomicIncrement     	(atomic_uint32& rDst)							{ return __sync_fetch_and_add(&rDst, 1); }
uint32 FAtomicDecrement     	(atomic_uint32& rDst)							{ return __sync_fetch_and_sub(&rDst, 1); }
uint32 FAtomicAdd           	(atomic_uint32& rDst, uint32 Add)				{ return __sync_fetch_and_add(&rDst, Add); }
uint32 FAtomicSub           	(atomic_uint32& rDst, uint32 Sub)				{ return __sync_fetch_and_sub(&rDst, Sub); }
uint32 FAtomicExchange      	(atomic_uint32& rDst, uint32 Val)				{ return __sync_lock_test_and_set(&rDst, 0); }
uint32 FAtomicCompareExchange	(atomic_uint32& rDst, uint32 Cmp, uint32 Val)	{ return __sync_val_compare_and_swap(&rDst, Cmp, Val); }

void* FAtomicExchange		 	(atomic_voidp& rDst, void* Val)					{ return __sync_lock_test_and_set(&rDst, 0); }
void* FAtomicCompareExchange	(atomic_voidp& rDst, void* Cmp, void* Val)		{ return __sync_val_compare_and_swap(&rDst, Cmp, Val); }

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	FTraverseDirectory
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
bool FTraverseDirectory(const FFilePath& Directory, bool bRecursive, FTraverseCallback* pCallback)
{
	DIR* pDir;
	struct stat Info;
	struct dirent* pEntry;

	FString Path;
	FString StatPath;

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
				FString SubDirectory;
				SubDirectory += pEntry->d_name;
				SubDirectory += "/";

				FFilePath NewDirectory = Directory;
				NewDirectory.Concat(SubDirectory);

				FTraverseDirectory(NewDirectory, true, pCallback);
			}

			pCallback->OnLeaveDirectory();
		}
		else
			pCallback->OnFile(Directory, pEntry->d_name);
	}

	closedir(pDir);

	return true;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	FFileCopy
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
bool FFileCopy(const FString& SourceFile, const FString& DestFile)
{
	// Ugly but I didn't have any time looking for an API function
	FString cmd = "cp ";
	cmd += SourceFile;
	cmd += " ";
	cmd += DestFile;

	return system(cmd.GetPtr()) == 0;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	FCreateDirectory
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
bool FCreateDirectory(const FString& Directory)
{
	// Ugly but I didn't have any time looking for an API function
	FString cmd = "mkdir ";
	cmd += Directory;

	return system(cmd.GetPtr()) == 0;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	FSetCurrentDirectory
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void FSetCurrentDirectory(const FString& Directory)
{
	// Ugly but I didn't have any time looking for an API function
	FString cmd = "chdir ";
	cmd += Directory;

	int ret = system(cmd.GetPtr());
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	FSystem::Trace
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void FSystem::Trace(const char* pFmt, ...)
{
	const int BufferSize = 4096;
	static char pBuffer[BufferSize];

	FCStringFormatPtr(pBuffer, BufferSize, &pFmt);

	printf("%s", pBuffer);
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	FSystemInitilize
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void FSystemInitilize()
{
//	QueryPerformanceCounter((LARGE_INTEGER *)&g_TimeStart);
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	FSystemFinalize
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void FSystemFinalize()
{
}

#endif
