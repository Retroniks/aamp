// ----------------------------------------------------------------
// File: unittest_filesystem.cpp
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#include <framework/base/types/guid.h>
#include <framework/base/platform/fileinfo.h>
#include <framework/base/platform/filesystem.h>
#include "unittest.h"

// ----------------------------------------------------------------
// Function:	FUnitTest_FFileSystem
// Description:	N/A
// ----------------------------------------------------------------
static int FUnitTest_FFileSystem()
{
	FGuid64 aGuid[2];
	aGuid[0].Generate();
	aGuid[1].Generate();

	const FString TempName0 = aGuid[0].GetStringValue();
	const FString TempName1 = aGuid[1].GetStringValue();

	// Test TouchFile without creating files
	if (FFileSystem::TouchFile(TempName0, false))
		return __LINE__;
	if (FFileSystem::FileExists(TempName0))
		return __LINE__;

	// Test TouchFile with creating files
	if (!FFileSystem::TouchFile(TempName0, true))
		return __LINE__;
	if (!FFileSystem::FileExists(TempName0))
		return __LINE__;

	// Write to file
	FFileHandle hTempFile = FFileSystem::OpenWrite(TempName0);
	if (hTempFile == F_FILE_INVALID_HANDLE)
		return __LINE__;
	if (FFileSystem::Write(hTempFile, "1234", 4) != 4)
		return __LINE__;
	if (!FFileSystem::Flush(hTempFile))
		return __LINE__;
	if (!FFileSystem::Close(hTempFile))
		return __LINE__;
	if (FFileSystem::GetFileSize(TempName0) != 4)
		return __LINE__;

	FFileInfo InitialInfo;
	if (!FFileSystem::GetFileInfo(TempName0, InitialInfo))
		return __LINE__;
	if (!InitialInfo.IsFile() || InitialInfo.m_Size != 4 || InitialInfo.m_ModifiedTime == 0 || InitialInfo.m_ChangeId == 0)
		return __LINE__;

	FFileInfo StableInfo;
	if (!FFileSystem::GetFileInfo(TempName0, StableInfo))
		return __LINE__;
	if (StableInfo.m_ChangeId != InitialInfo.m_ChangeId)
		return __LINE__;

	// Touch
	FFileSystem::TouchFile(TempName0, true);

	// Verify what we wrote is still there
	hTempFile = FFileSystem::OpenRead(TempName0);
	if (hTempFile == F_FILE_INVALID_HANDLE)
		return __LINE__;
	if (!FFileSystem::Seek(hTempFile, FSeekOrigin::END, 0))
		return __LINE__;
	const fint FileSize = FFileSystem::GetPosition(hTempFile);
	if (FileSize != 4)
		return __LINE__;
	if (!FFileSystem::Seek(hTempFile, FSeekOrigin::BEGIN, 1))
		return __LINE__;
	if (!FFileSystem::Seek(hTempFile, FSeekOrigin::CURRENT, 1))
		return __LINE__;
	char aRead[2];
	if (FFileSystem::Read(hTempFile, aRead, sizeof(aRead)) != sizeof(aRead))
		return __LINE__;
	if (aRead[0] != '3' || aRead[1] != '4')
		return __LINE__;
	if (!FFileSystem::Close(hTempFile))
		return __LINE__;

	FFileInfo TouchedInfo;
	if (!FFileSystem::GetFileInfo(TempName0, TouchedInfo))
		return __LINE__;
	if (TouchedInfo.m_ChangeId == InitialInfo.m_ChangeId)
		return __LINE__;

	// Rewrite
	hTempFile = FFileSystem::OpenWrite(TempName0);
	if (hTempFile == F_FILE_INVALID_HANDLE || FFileSystem::Write(hTempFile, "56789", 5) != 5)
		return __LINE__;
	if (!FFileSystem::Close(hTempFile))
		return __LINE__;

	FFileInfo RewrittenInfo;
	if (!FFileSystem::GetFileInfo(TempName0, RewrittenInfo))
		return __LINE__;
	if (!RewrittenInfo.IsFile() || RewrittenInfo.m_Size != 5 || RewrittenInfo.m_ChangeId == TouchedInfo.m_ChangeId)
		return __LINE__;

	// Rename and replace an existing destination
	if (!FFileSystem::TouchFile(TempName1, true))
		return __LINE__;
	if (!FFileSystem::RenameFile(TempName0, TempName1))
		return __LINE__;
	if (FFileSystem::FileExists(TempName0) || !FFileSystem::FileExists(TempName1))
		return __LINE__;
	if (FFileSystem::GetFileSize(TempName1) != 5)
		return __LINE__;

	// Copy and replace an existing destination
	if (!FFileSystem::TouchFile(TempName0, true))
		return __LINE__;
	if (!FFileSystem::CopyFile(TempName1, TempName0))
		return __LINE__;
	if (!FFileSystem::FileExists(TempName0))
		return __LINE__;
	if (FFileSystem::GetFileSize(TempName0) != 5)
		return __LINE__;

	// Delete
	FFileSystem::DeleteFile(TempName0);
	FFileSystem::DeleteFile(TempName1);
	if (FFileSystem::FileExists(TempName0) || FFileSystem::FileExists(TempName1))
		return __LINE__;
	if (FFileSystem::GetFileInfo(TempName0, StableInfo))
		return __LINE__;

	// Directory exists
	if (FFileSystem::DirectoryExists(TempName0))
		return __LINE__;

	// Directory create
	if (!FFileSystem::CreateDirectory(TempName0))
		return __LINE__;
	if (!FFileSystem::DirectoryExists(TempName0))
		return __LINE__;
	if (FFileSystem::FileExists(TempName0))
		return __LINE__;
	if (FFileSystem::GetFileSize(TempName0) != -1)
		return __LINE__;
	FFileInfo DirectoryInfo;
	if (!FFileSystem::GetFileInfo(TempName0, DirectoryInfo))
		return __LINE__;
	if (!DirectoryInfo.IsDirectory())
		return __LINE__;

	// Recursive directory create with a dot in the directory names
	const FPath NestedDirectory = FPath::ConstructDirectory(TempName0 + "/a.x/b");
	if (!FFileSystem::CreateDirectories(NestedDirectory))
		return __LINE__;
	if (!FFileSystem::DirectoryExists(NestedDirectory))
		return __LINE__;

	const FPath RootDatFile = FPath::ConstructDirectory(TempName0 + "/") + FPath::ConstructFilename("root.dat");
	const FPath RootTxtFile = FPath::ConstructDirectory(TempName0 + "/") + FPath::ConstructFilename("root.txt");
	const FPath NestedDatFile = NestedDirectory + FPath::ConstructFilename("nested.dat");
	if (!FFileSystem::TouchFile(RootDatFile, true))
		return __LINE__;
	if (!FFileSystem::TouchFile(RootTxtFile, true))
		return __LINE__;
	if (!FFileSystem::TouchFile(NestedDatFile, true))
		return __LINE__;

	const FUniqueArray<FPath> RecursiveFiles = FFileSystem::CollectFiles(TempName0 + "/*.dat");
	if (RecursiveFiles.GetNum() != 2 || !RecursiveFiles.Exists(RootDatFile) || !RecursiveFiles.Exists(NestedDatFile))
		return __LINE__;

	const FUniqueArray<FPath> NonRecursiveGlob = FFileSystem::CollectGlob(TempName0 + "/*.dat");
	if (NonRecursiveGlob.GetNum() != 1 || !NonRecursiveGlob.Exists(RootDatFile))
		return __LINE__;

	const FUniqueArray<FPath> RecursiveGlobCompact = FFileSystem::CollectGlob(TempName0 + "/**.dat");
	if (RecursiveGlobCompact.GetNum() != 2 || !RecursiveGlobCompact.Exists(RootDatFile) || !RecursiveGlobCompact.Exists(NestedDatFile))
		return __LINE__;

	const FUniqueArray<FPath> RecursiveGlobDirectory = FFileSystem::CollectGlob(TempName0 + "/**/*.dat");
	if (!(RecursiveGlobDirectory == RecursiveGlobCompact))
		return __LINE__;

	if (FFileSystem::CollectGlob(TempName0 + "/**.DAT").GetNum() != 0)
		return __LINE__;
	const FUniqueArray<FPath> RecursiveGlobCaseInsensitive = FFileSystem::CollectGlob(TempName0 + "/**.DAT", false);
	if (!(RecursiveGlobCaseInsensitive == RecursiveGlobCompact))
		return __LINE__;

	// Directory delete
	if (!FFileSystem::DeleteFile(NestedDatFile))
		return __LINE__;
	if (!FFileSystem::DeleteFile(RootTxtFile))
		return __LINE__;
	if (!FFileSystem::DeleteFile(RootDatFile))
		return __LINE__;
	if (!FFileSystem::DeleteDirectory(NestedDirectory))
		return __LINE__;
	if (!FFileSystem::DeleteDirectory(TempName0 + "/a.x"))
		return __LINE__;
	if (!FFileSystem::DeleteDirectory(TempName0))
		return __LINE__;
	if (FFileSystem::DirectoryExists(TempName0))
		return __LINE__;

	return 0;
}
F_UNITTEST_REGISTER("FFileSystem", nullptr, FUnitTest_FFileSystem);
