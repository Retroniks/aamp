// ----------------------------------------------------------------
// File: unittest_archiveutil.cpp
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#include <framework/base/types/guid.h>
#include <framework/base/platform/filesystem.h>
#include <framework/base/io/archive.h>
#include <framework/base/io/archiveutil.h>
#include <framework/base/io/stream.h>
#include "unittest.h"

// ----------------------------------------------------------------
// Function:	WriteTestFile
// Description:	Write a text file to disk
// ----------------------------------------------------------------
static bool WriteTestFile(const FString& Path, const FString& Contents)
{
	const FFileHandle hFile = FFileSystem::OpenWrite(Path);
	if (hFile == F_FILE_INVALID_HANDLE)
		return false;

	const bool bWritten = FFileSystem::Write(hFile, Contents.GetPtr(), Contents.GetLength()) == Contents.GetLength();

	return FFileSystem::Close(hFile) && bWritten;
}

// ----------------------------------------------------------------
// Function:	ContainsExactly
// Description:	Returns true if the files are the root with each of the relative paths and nothing else
// ----------------------------------------------------------------
static bool ContainsExactly(const FUniqueArray<FPath>& Files, const FString& Root, const FArray<FString>& RelativePaths)
{
	if (Files.GetNum() != RelativePaths.GetNum())
		return false;

	for (const FString& RelativePath : RelativePaths)
	{
		if (!Files.Exists(FPath::ConstructFilename(Root + RelativePath)))
			return false;
	}

	return true;
}

// ----------------------------------------------------------------
// Function:	TestCollectGlob
// Description:	Collect globs in the test directory
// ----------------------------------------------------------------
static int TestCollectGlob(const FString& Root, const FString& Contents)
{
	// A glob that isn't recursive doesn't search the zip archives
	if (!ContainsExactly(FArchiveUtil::CollectGlob(Root + "*.mod", false), Root, { "a.mod" }))
		return __LINE__;

	// A recursive glob searches the zip archives that it doesn't match
	if (!ContainsExactly(FArchiveUtil::CollectGlob(Root + "**.mod", false), Root, { "a.mod", "sub/b.MOD", "pack.zip/x.mod", "pack.zip/dir/y.mod" }))
		return __LINE__;
	if (!ContainsExactly(FArchiveUtil::CollectGlob(Root + "**.mod"), Root, { "a.mod", "pack.zip/x.mod", "pack.zip/dir/y.mod" }))
		return __LINE__;

	// A zip archive that matches is collected without searching it
	if (!ContainsExactly(FArchiveUtil::CollectGlob(Root + "**.zip"), Root, { "pack.zip" }))
		return __LINE__;

	// A base inside a zip archive collects from that archive, without the directory entries and the zip archives inside it
	if (!ContainsExactly(FArchiveUtil::CollectGlob(Root + "pack.zip/dir/*.mod"), Root, { "pack.zip/dir/y.mod" }))
		return __LINE__;
	if (!ContainsExactly(FArchiveUtil::CollectGlob(Root + "pack.zip/DIR/*.MOD", false), Root, { "pack.zip/dir/y.mod" }))
		return __LINE__;
	if (!ContainsExactly(FArchiveUtil::CollectGlob(Root + "pack.zip/**"), Root, { "pack.zip/x.mod", "pack.zip/dir/y.mod", "pack.zip/dir/Z.txt", "pack.zip/inner.zip" }))
		return __LINE__;

	// A collected compound path opens the file in the zip archive
	FArchiveReader ArchiveReader;
	FUniquePtr<FReader> Reader = ArchiveReader.OpenFile(Root + "pack.zip/dir/y.mod");
	if (Reader == nullptr || Reader->GetSize() != Contents.GetLength())
		return __LINE__;

	FString Read;
	Read.SetLength(Contents.GetLength());
	if (Reader->Read(Read.GetPtr(), Contents.GetLength()) != Contents.GetLength() || Read != Contents)
		return __LINE__;

	return 0;
}

// ----------------------------------------------------------------
// Function:	FUnitTest_ArchiveUtil_CollectGlob
// Description:	N/A
// ----------------------------------------------------------------
static int FUnitTest_ArchiveUtil_CollectGlob()
{
	FGuid64 Guid;
	Guid.Generate();

	const FString Root = Guid.GetStringValue() + "/";
	const FString Contents = "dir-y-contents";

	if (!FFileSystem::CreateDirectories(FPath::ConstructDirectory(Root + "sub/")))
		return __LINE__;
	if (!WriteTestFile(Root + "a.mod", "a"))
		return __LINE__;
	if (!WriteTestFile(Root + "sub/b.MOD", "b"))
		return __LINE__;

	{
		FArchiveWriter Writer;
		if (!Writer.Open(Root + "pack.zip"))
			return __LINE__;
		if (!Writer.AddFile("x.mod", "x", 1))
			return __LINE__;
		if (!Writer.AddFile("dir/", nullptr, 0))
			return __LINE__;
		if (!Writer.AddFile("dir/y.mod", Contents.GetPtr(), Contents.GetLength()))
			return __LINE__;
		if (!Writer.AddFile("dir/Z.txt", "z", 1))
			return __LINE__;
		if (!Writer.AddFile("inner.zip", "i", 1))
			return __LINE__;
		Writer.Close();
	}

	const int Result = TestCollectGlob(Root, Contents);

	FFileSystem::DeleteFile(Root + "pack.zip");
	FFileSystem::DeleteFile(Root + "sub/b.MOD");
	FFileSystem::DeleteFile(Root + "a.mod");
	FFileSystem::DeleteDirectory(Root + "sub");
	FFileSystem::DeleteDirectory(Guid.GetStringValue());

	return Result;
}
F_UNITTEST_REGISTER("FArchiveUtil", "CollectGlob", FUnitTest_ArchiveUtil_CollectGlob);
