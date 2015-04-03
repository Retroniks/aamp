// ----------------------------------------------------------------
// File: unittest_filesystem.cpp
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#include <framework/base/types/guid.h>
#include <framework/base/stream/filesystem.h>
#include "unittester.h"

// ----------------------------------------------------------------
// Function:	FUnitTest_FileSystem
// Description: N/A
// ----------------------------------------------------------------
static int FUnitTest_FileSystem()
{
	FGuid64 Guid;
	Guid.Generate();

	FFileHandle hTempFile;
	const FString TempFile = Guid.GetStringValue();
	
	// Test FileTouch without creating files
	FFileSystem::FileTouch(TempFile, false);
	if (FFileSystem::FileExist(TempFile))
		return 1;

	// Test FileTouch with creating files
	FFileSystem::FileTouch(TempFile, true);
	if (!FFileSystem::FileExist(TempFile))
		return 2;

	// Write to file
	hTempFile = FFileSystem::FileOpen(TempFile, FFileSystem::FILE_OPEN_WRITE);
	FFileSystem::FileWrite(hTempFile, "1234", 4);
	FFileSystem::FileClose(hTempFile);

	// Touch
	FFileSystem::FileTouch(TempFile, true);

	// Verify what we wrote is still there 
	hTempFile = FFileSystem::FileOpen(TempFile, FFileSystem::FILE_OPEN_READ);
	FFileSystem::FileSeekEnd(hTempFile, 0);
	const fint FileSize = FFileSystem::FilePosition(hTempFile);
	FFileSystem::FileClose(hTempFile);
	if (FileSize != 4)
		return 3;

	// Delete
	FFileSystem::FileDelete(TempFile);
	if (FFileSystem::FileExist(TempFile))
		return 4;

	return 0;
}
F_UNITTEST_REGISTER("FileSystem", FUnitTest_FileSystem);
