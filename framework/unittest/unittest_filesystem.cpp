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
	const FString& TempFile = FGuid64().GetStringValue();
	
	FFileSystem::FileTouch(TempFile, false);
	if (FFileSystem::FileExist(TempFile))
		return 1;

	FFileSystem::FileTouch(TempFile, true);
	if (!FFileSystem::FileExist(TempFile))
		return 2;

	FFileSystem::FileDelete(TempFile);
	if (FFileSystem::FileExist(TempFile))
		return 3;

	return 0;
}
F_UNITTEST_REGISTER("FileSystem", FUnitTest_FileSystem);
