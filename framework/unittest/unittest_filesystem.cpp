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
	FGuid64 aGuid[2];
	aGuid[0].Generate();
	aGuid[1].Generate();

	const FString TempName0 = aGuid[0].GetStringValue();
	const FString TempName1 = aGuid[1].GetStringValue();
	
	// Test FileTouch without creating files
	FFileSystem::FileTouch(TempName0, false);
	if (FFileSystem::FileExist(TempName0))
		return 1;

	// Test FileTouch with creating files
	FFileSystem::FileTouch(TempName0, true);
	if (!FFileSystem::FileExist(TempName0))
		return 2;

	// Write to file
	FFileHandle hTempFile = FFileSystem::FileOpen(TempName0, FFileSystem::FILE_OPEN_WRITE);
	FFileSystem::FileWrite(hTempFile, "1234", 4);
	FFileSystem::FileClose(hTempFile);

	// Touch
	FFileSystem::FileTouch(TempName0, true);

	// Verify what we wrote is still there 
	hTempFile = FFileSystem::FileOpen(TempName0, FFileSystem::FILE_OPEN_READ);
	FFileSystem::FileSeekEnd(hTempFile, 0);
	const fint FileSize = FFileSystem::FilePosition(hTempFile);
	FFileSystem::FileClose(hTempFile);
	if (FileSize != 4)
		return 3;

	// Rename
	FFileSystem::FileRename(TempName0, TempName1);
	if (FFileSystem::FileExist(TempName0) || !FFileSystem::FileExist(TempName1))
		return 4;

	// Copy
	FFileSystem::FileCopy(TempName1, TempName0);
	if (!FFileSystem::FileExist(TempName0))
		return 5;

	// Delete
	FFileSystem::FileDelete(TempName0);
	FFileSystem::FileDelete(TempName1);
	if (FFileSystem::FileExist(TempName0) || FFileSystem::FileExist(TempName1))
		return 6;

	return 0;
}
F_UNITTEST_REGISTER("FileSystem", FUnitTest_FileSystem);
