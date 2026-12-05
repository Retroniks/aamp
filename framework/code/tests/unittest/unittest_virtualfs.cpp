// ----------------------------------------------------------------
// File: unittest_virtualfs.cpp
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#include <atomic>
#include <framework/base/types/guid.h>
#include <framework/base/concurrency/threadpool.h>
#include <framework/base/platform/fileinfo.h>
#include <framework/base/platform/filesystem.h>
#include <framework/base/platform/platform.h>
#include <framework/base/container/stringtools.h>
#include <framework/base/io/virtualfilesystem.h>
#include <framework/base/io/mount.h>
#include <framework/base/io/archive.h>
#include <framework/base/io/filestream.h>
#include <framework/base/io/memorystream.h>
#include <framework/base/log/threadlogger.h>
#include "unittest.h"

// ----------------------------------------------------------------
// Function:	WriteDiskFile
// Description:	Helper to write a small text file to disk
// ----------------------------------------------------------------
static bool WriteDiskFile(const FString& Path, const FString& Contents)
{
	const FFileHandle hFile = FFileSystem::OpenWrite(Path);
	if (hFile == F_FILE_INVALID_HANDLE)
		return false;

	FFileSystem::Write(hFile, Contents.GetPtr(), Contents.GetLength());
	FFileSystem::Close(hFile);
	return true;
}

// ----------------------------------------------------------------
// Function:	ReaderEquals
// Description:	Helper that reads a whole reader and compares the bytes
// ----------------------------------------------------------------
static bool ReaderEquals(FReader* pReader, const FString& Expected)
{
	if (pReader == nullptr || !pReader->IsReady())
		return false;

	const fint Size = pReader->GetSize();
	if (int(Size) != Expected.GetLength())
		return false;

	FArray<char> Buffer;
	Buffer.Expand(int(Size));
	if (pReader->Read(Buffer.GetPtr(), Size) != Size)
		return false;

	const FString Actual(Buffer.GetPtr(), int(Size));
	return Actual == Expected;
}

// ----------------------------------------------------------------
// Class:		FWalkCollector
// Description:	Collects VFS walk callbacks for unit tests
// ----------------------------------------------------------------
class FWalkCollector final : public FFileSystemWalker
{
public:
	virtual void OnWalkFile(const FPath&, const FPath& FilePath) override
	{
		m_Files.Insert(FilePath);
	}

	virtual void OnEnterDirectory(const FPath&, const FPath& DirectoryPath) override
	{
		m_Directories.Insert(DirectoryPath);
	}

	FUniqueArray<FPath> m_Files;
	FUniqueArray<FPath> m_Directories;
};

// ----------------------------------------------------------------
// Class:		FWalkSequenceCollector
// Description:	Collects VFS walk callback order for unit tests
// ----------------------------------------------------------------
class FWalkSequenceCollector final : public FFileSystemWalker
{
public:
	virtual void OnWalkFile(const FPath&, const FPath& FilePath) override
	{
		m_Events.PushBack(FStringFormat("file %s", FilePath.GetPtr()));
	}

	virtual void OnEnterDirectory(const FPath&, const FPath& DirectoryPath) override
	{
		m_Events.PushBack(FStringFormat("enter %s", DirectoryPath.GetPtr()));
	}

	virtual void OnLeaveDirectory(const FPath&, const FPath& DirectoryPath) override
	{
		m_Events.PushBack(FStringFormat("leave %s", DirectoryPath.GetPtr()));
	}

	FArray<FString> m_Events;
};

// ----------------------------------------------------------------
// Function:	FUnitTest_VFS_DefaultDriveAndDisk
// Description:	N/A
// ----------------------------------------------------------------
static int FUnitTest_VFS_DefaultDriveAndDisk()
{
	FVirtualFileSystem::UnmountAll();

	FGuid64 Guid;
	Guid.Generate();
	const FString DirName = Guid.GetStringValue();
	if (!FFileSystem::CreateDirectory(DirName))
		return __LINE__;

	const FString FilePath = DirName + "/hello.txt";
	const FString Contents = "default-drive";
	if (!WriteDiskFile(FilePath, Contents))
		return __LINE__;

	FVirtualFileSystem::Mount("", FPath::ConstructDirectory(DirName), false);

	auto Reader = FVirtualFileSystem::OpenRead("hello.txt");
	if (!ReaderEquals(Reader.GetPtr(), Contents))
		return __LINE__;

	if (FVirtualFileSystem::OpenRead("does-not-exist.bin").IsValid())
		return __LINE__;
	if (FVirtualFileSystem::OpenRead("").IsValid())
		return __LINE__;
	if (!FVirtualFileSystem::FileExists("hello.txt"))
		return __LINE__;

	if (FVirtualFileSystem::UnmountAll() != 1)
		return __LINE__;
	Reader.Reset();
	FFileSystem::DeleteFile(FilePath);
	FFileSystem::DeleteDirectory(DirName);
	return 0;
}
F_UNITTEST_REGISTER("FVirtualFileSystem", "DefaultDriveAndDisk", FUnitTest_VFS_DefaultDriveAndDisk);

// ----------------------------------------------------------------
// Function:	FUnitTest_VFS_DriveResolve
// Description:	N/A
// ----------------------------------------------------------------
static int FUnitTest_VFS_DriveResolve()
{
	FVirtualFileSystem::UnmountAll();

	FGuid64 Guid;
	Guid.Generate();
	const FString DirName = Guid.GetStringValue();
	if (!FFileSystem::CreateDirectory(DirName))
		return __LINE__;

	const FString FilePath = DirName + "/foo.txt";
	const FString Contents = "data-drive";
	if (!WriteDiskFile(FilePath, Contents))
		return __LINE__;

	FVirtualFileSystem::Mount("data", FPath::ConstructDirectory(DirName), false);

	if (!ReaderEquals(FVirtualFileSystem::OpenRead("data:/foo.txt").GetPtr(), Contents))
		return __LINE__;
	// A drive-less lookup must not resolve through the data drive
	if (FVirtualFileSystem::OpenRead("foo.txt").IsValid())
		return __LINE__;
	// A different drive name must not match
	if (FVirtualFileSystem::OpenRead("database:/foo.txt").IsValid())
		return __LINE__;

	if (FVirtualFileSystem::UnmountAll() != 1)
		return __LINE__;
	FFileSystem::DeleteFile(FilePath);
	FFileSystem::DeleteDirectory(DirName);
	return 0;
}
F_UNITTEST_REGISTER("FVirtualFileSystem", "DriveResolve", FUnitTest_VFS_DriveResolve);

// ----------------------------------------------------------------
// Function:	FUnitTest_VFS_RejectEscapingPath
// Description:	N/A
// ----------------------------------------------------------------
static int FUnitTest_VFS_RejectEscapingPath()
{
	FVirtualFileSystem::UnmountAll();

	FGuid64 Guid;
	Guid.Generate();
	const FString BaseDir = Guid.GetStringValue();
	const FString MountDir = BaseDir + "/root";
	const FString OutsideReadFile = BaseDir + "/outside.txt";
	const FString OutsideWriteFile = BaseDir + "/escaped.txt";
	int Result = 0;

	if (!FFileSystem::CreateDirectory(BaseDir) || !FFileSystem::CreateDirectory(MountDir))
		Result = __LINE__;
	else if (!WriteDiskFile(OutsideReadFile, "outside"))
		Result = __LINE__;
	else if (!FVirtualFileSystem::Mount("data", FPath::ConstructDirectory(MountDir), true))
		Result = __LINE__;
	else if (FVirtualFileSystem::OpenRead("data:/../outside.txt").IsValid())
		Result = __LINE__;
	else if (FVirtualFileSystem::FileExists("data:/../outside.txt"))
		Result = __LINE__;
	else if (FVirtualFileSystem::OpenWrite("data:/../escaped.txt").IsValid())
		Result = __LINE__;

	FVirtualFileSystem::UnmountAll();
	FFileSystem::DeleteFile(OutsideReadFile);
	FFileSystem::DeleteFile(OutsideWriteFile);
	FFileSystem::DeleteDirectory(MountDir);
	FFileSystem::DeleteDirectory(BaseDir);
	return Result;
}
F_UNITTEST_REGISTER("FVirtualFileSystem", "RejectEscapingPath", FUnitTest_VFS_RejectEscapingPath);

// ----------------------------------------------------------------
// Function:	FUnitTest_VFS_OverlayOrder
// Description:	N/A
// ----------------------------------------------------------------
static int FUnitTest_VFS_OverlayOrder()
{
	FVirtualFileSystem::UnmountAll();

	FGuid64 Guid0;
	FGuid64 Guid1;
	Guid0.Generate();
	Guid1.Generate();
	const FString Dir0 = Guid0.GetStringValue();
	const FString Dir1 = Guid1.GetStringValue();
	if (!FFileSystem::CreateDirectory(Dir0) || !FFileSystem::CreateDirectory(Dir1))
		return __LINE__;

	const FString File0 = Dir0 + "/a.txt";
	const FString File1 = Dir1 + "/a.txt";
	if (!WriteDiskFile(File0, "base") || !WriteDiskFile(File1, "patch"))
		return __LINE__;

	// Mount base first then patch on top: last-mounted wins
	FVirtualFileSystem::Mount("data", FPath::ConstructDirectory(Dir0), false);
	FVirtualFileSystem::Mount("data", FPath::ConstructDirectory(Dir1), false);

	{
		FUniquePtr<FReader> Reader = FVirtualFileSystem::OpenRead("data:/a.txt");
		if (!ReaderEquals(Reader.GetPtr(), "patch"))
			return __LINE__;
		if (Reader->GetSourceName() != FStaticString("data:/a.txt"))
			return __LINE__;
	}
	{
		const FUniqueArray<FPath> Files = FVirtualFileSystem::CollectGlob("data:/*.txt");
		if (Files.GetNum() != 1 || !Files.Exists(FPath::ConstructFilename("data:/a.txt")))
			return __LINE__;
	}

	if (FVirtualFileSystem::UnmountAll() != 2)
		return __LINE__;
	FFileSystem::DeleteFile(File0);
	FFileSystem::DeleteFile(File1);
	FFileSystem::DeleteDirectory(Dir0);
	FFileSystem::DeleteDirectory(Dir1);
	return 0;
}
F_UNITTEST_REGISTER("FVirtualFileSystem", "OverlayOrder", FUnitTest_VFS_OverlayOrder);

// ----------------------------------------------------------------
// Function:	FUnitTest_VFS_Archive
// Description:	N/A
// ----------------------------------------------------------------
static int FUnitTest_VFS_Archive()
{
	FVirtualFileSystem::UnmountAll();

	FGuid64 Guid;
	Guid.Generate();
	const FString ZipPath = Guid.GetStringValue() + ".zip";
	const FString Contents = "archived-bytes";

	{
		FArchiveWriter Writer;
		if (!Writer.Open(ZipPath))
			return __LINE__;
		if (!Writer.AddFile("tex/x.dat", Contents.GetPtr(), Contents.GetLength()))
			return __LINE__;
		Writer.Close();
	}

	if (!FVirtualFileSystem::MountArchive("data", ZipPath))
		return __LINE__;

	{
		FUniquePtr<FReader> Reader = FVirtualFileSystem::OpenRead("data:/tex/x.dat");
		if (!ReaderEquals(Reader.GetPtr(), Contents))
			return __LINE__;
		if (Reader->GetSourceName() != FStaticString("data:/tex/x.dat"))
			return __LINE__;
	}

	FFileInfo Info;
	if (!FVirtualFileSystem::GetFileInfo("data:/tex/x.dat", Info))
		return __LINE__;
	if (!Info.IsFile() || Info.m_Size != Contents.GetLength() || Info.m_ChangeId == 0)
		return __LINE__;
	if (FVirtualFileSystem::GetFileInfo("data:/tex/missing.dat", Info))
		return __LINE__;
	if (FVirtualFileSystem::DeleteFile("data:/tex/x.dat"))
		return __LINE__;
	if (!FVirtualFileSystem::FileExists("data:/tex/x.dat"))
		return __LINE__;

	{
		FThreadLogger Logger(FThreadLogger::SUPPRESS_WARNING);
		FScopeLogger ScopeLogger(&Logger);
		if (FVirtualFileSystem::OpenRead("data:/tex/missing.dat").IsValid())
			return __LINE__;
		if (Logger.GetNumWarnings() != 0)
			return __LINE__;
	}

	if (FVirtualFileSystem::UnmountAll() != 1)
		return __LINE__;
	FFileSystem::DeleteFile(ZipPath);
	return 0;
}
F_UNITTEST_REGISTER("FVirtualFileSystem", "Archive", FUnitTest_VFS_Archive);

// ----------------------------------------------------------------
// Function:	FUnitTest_VFS_CollectRoundTrip
// Description:	N/A
// ----------------------------------------------------------------
static int FUnitTest_VFS_CollectRoundTrip()
{
	FVirtualFileSystem::UnmountAll();

	FGuid64 Guid;
	Guid.Generate();
	const FString DirName = Guid.GetStringValue();
	if (!FFileSystem::CreateDirectory(DirName))
		return __LINE__;

	const FString FileA = DirName + "/a.dat";
	const FString FileB = DirName + "/b.dat";
	if (!WriteDiskFile(FileA, "aaa") || !WriteDiskFile(FileB, "bbb"))
		return __LINE__;

	FVirtualFileSystem::Mount("data", FPath::ConstructDirectory(DirName), false);

	const FUniqueArray<FPath> Files = FVirtualFileSystem::CollectFiles("data:/*.dat");
	if (Files.GetNum() != 2)
		return __LINE__;

	// Each collected path must round-trip back into Open
	for (const FPath& Filename : Files)
	{
		if (!FVirtualFileSystem::OpenRead(Filename).IsValid())
			return __LINE__;
	}

	if (FVirtualFileSystem::UnmountAll() != 1)
		return __LINE__;
	FFileSystem::DeleteFile(FileA);
	FFileSystem::DeleteFile(FileB);
	FFileSystem::DeleteDirectory(DirName);
	return 0;
}
F_UNITTEST_REGISTER("FVirtualFileSystem", "CollectRoundTrip", FUnitTest_VFS_CollectRoundTrip);

// ----------------------------------------------------------------
// Function:	FUnitTest_VFS_WalkDirectoryMount
// Description:	N/A
// ----------------------------------------------------------------
static int FUnitTest_VFS_WalkDirectoryMount()
{
	FVirtualFileSystem::UnmountAll();

	FGuid64 Guid;
	Guid.Generate();
	const FString DirName = Guid.GetStringValue();
	if (!FFileSystem::CreateDirectory(DirName))
		return __LINE__;
	if (!FFileSystem::CreateDirectory(DirName + "/sub"))
		return __LINE__;
	if (!FFileSystem::CreateDirectory(DirName + "/sub/nested"))
		return __LINE__;
	if (!WriteDiskFile(DirName + "/root.dat", "root"))
		return __LINE__;
	if (!WriteDiskFile(DirName + "/root.txt", "text"))
		return __LINE__;
	if (!WriteDiskFile(DirName + "/sub/child.dat", "child"))
		return __LINE__;
	if (!WriteDiskFile(DirName + "/sub/nested/deep.dat", "deep"))
		return __LINE__;

	FVirtualFileSystem::Mount("data", FPath::ConstructDirectory(DirName), false);

	if (!FVirtualFileSystem::DirectoryExists("data:/"))
		return __LINE__;
	if (!FVirtualFileSystem::DirectoryExists("data:/sub/"))
		return __LINE__;
	if (FVirtualFileSystem::DirectoryExists("data:/root.dat"))
		return __LINE__;
	if (FVirtualFileSystem::DirectoryExists("data:/missing/"))
		return __LINE__;
	FFileInfo SubInfo;
	if (!FVirtualFileSystem::GetFileInfo("data:/sub/", SubInfo))
		return __LINE__;
	if (!SubInfo.IsDirectory())
		return __LINE__;

	FWalkCollector NonRecursive;
	if (!FVirtualFileSystem::Walk("data:/", "*.dat", false, NonRecursive))
		return __LINE__;
	if (!NonRecursive.m_Files.Exists(FPath::ConstructFilename("root.dat")))
		return __LINE__;
	if (NonRecursive.m_Files.Exists(FPath::ConstructFilename("root.txt")))
		return __LINE__;
	if (NonRecursive.m_Files.Exists(FPath::ConstructFilename("sub/child.dat")))
		return __LINE__;
	if (!NonRecursive.m_Directories.Exists(FPath::ConstructDirectory("sub/")))
		return __LINE__;

	FWalkCollector Recursive;
	if (!FVirtualFileSystem::Walk("data:/", "*.dat", true, Recursive))
		return __LINE__;
	if (!Recursive.m_Files.Exists(FPath::ConstructFilename("root.dat")))
		return __LINE__;
	if (!Recursive.m_Files.Exists(FPath::ConstructFilename("sub/child.dat")))
		return __LINE__;
	if (!Recursive.m_Files.Exists(FPath::ConstructFilename("sub/nested/deep.dat")))
		return __LINE__;
	if (!Recursive.m_Directories.Exists(FPath::ConstructDirectory("sub/")))
		return __LINE__;
	if (!Recursive.m_Directories.Exists(FPath::ConstructDirectory("sub/nested/")))
		return __LINE__;

	const FUniqueArray<FPath> NonRecursiveGlob = FVirtualFileSystem::CollectGlob("data:/*.dat");
	if (NonRecursiveGlob.GetNum() != 1 || !NonRecursiveGlob.Exists(FPath::ConstructFilename("data:/root.dat")))
		return __LINE__;

	const FUniqueArray<FPath> RecursiveGlobCompact = FVirtualFileSystem::CollectGlob("data:/**.dat");
	if (RecursiveGlobCompact.GetNum() != 3 ||
		!RecursiveGlobCompact.Exists(FPath::ConstructFilename("data:/root.dat")) ||
		!RecursiveGlobCompact.Exists(FPath::ConstructFilename("data:/sub/child.dat")) ||
		!RecursiveGlobCompact.Exists(FPath::ConstructFilename("data:/sub/nested/deep.dat")))
		return __LINE__;

	const FUniqueArray<FPath> RecursiveGlobDirectory = FVirtualFileSystem::CollectGlob("data:/**/*.dat");
	if (!(RecursiveGlobDirectory == RecursiveGlobCompact))
		return __LINE__;

	if (FVirtualFileSystem::CollectGlob("data:/**.DAT").GetNum() != 0)
		return __LINE__;
	const FUniqueArray<FPath> RecursiveGlobCaseInsensitive = FVirtualFileSystem::CollectGlob("data:/**.DAT", false);
	if (!(RecursiveGlobCaseInsensitive == RecursiveGlobCompact))
		return __LINE__;

	if (FVirtualFileSystem::Walk("data:/../", "*.dat", true, Recursive))
		return __LINE__;

	if (FVirtualFileSystem::UnmountAll() != 1)
		return __LINE__;
	FFileSystem::DeleteFile(DirName + "/sub/nested/deep.dat");
	FFileSystem::DeleteFile(DirName + "/sub/child.dat");
	FFileSystem::DeleteFile(DirName + "/root.txt");
	FFileSystem::DeleteFile(DirName + "/root.dat");
	FFileSystem::DeleteDirectory(DirName + "/sub/nested");
	FFileSystem::DeleteDirectory(DirName + "/sub");
	FFileSystem::DeleteDirectory(DirName);
	return 0;
}
F_UNITTEST_REGISTER("FVirtualFileSystem", "WalkDirectoryMount", FUnitTest_VFS_WalkDirectoryMount);

// ----------------------------------------------------------------
// Function:	FUnitTest_VFS_WalkArchiveMount
// Description:	N/A
// ----------------------------------------------------------------
static int FUnitTest_VFS_WalkArchiveMount()
{
	FVirtualFileSystem::UnmountAll();

	FGuid64 Guid;
	Guid.Generate();
	const FString ZipPath = Guid.GetStringValue() + ".zip";

	{
		FArchiveWriter Writer;
		if (!Writer.Open(ZipPath))
			return __LINE__;
		if (!Writer.AddFile("root.dat", "root", 4))
			return __LINE__;
		if (!Writer.AddFile("tex/a.dat", "a", 1))
			return __LINE__;
		if (!Writer.AddFile("tex/nested/b.dat", "b", 1))
			return __LINE__;
		Writer.Close();
	}

	if (!FVirtualFileSystem::MountArchive("data", ZipPath))
		return __LINE__;

	if (!FVirtualFileSystem::DirectoryExists("data:/tex/"))
		return __LINE__;
	if (!FVirtualFileSystem::DirectoryExists("data:/tex/nested/"))
		return __LINE__;
	FFileInfo TexInfo;
	if (!FVirtualFileSystem::GetFileInfo("data:/tex/", TexInfo))
		return __LINE__;
	if (!TexInfo.IsDirectory())
		return __LINE__;

	FWalkCollector NonRecursive;
	if (!FVirtualFileSystem::Walk("data:/", "*.dat", false, NonRecursive))
		return __LINE__;
	if (!NonRecursive.m_Files.Exists(FPath::ConstructFilename("root.dat")))
		return __LINE__;
	if (NonRecursive.m_Files.Exists(FPath::ConstructFilename("tex/a.dat")))
		return __LINE__;
	if (!NonRecursive.m_Directories.Exists(FPath::ConstructDirectory("tex/")))
		return __LINE__;

	FWalkCollector Recursive;
	if (!FVirtualFileSystem::Walk("data:/", "*.dat", true, Recursive))
		return __LINE__;
	if (!Recursive.m_Files.Exists(FPath::ConstructFilename("root.dat")))
		return __LINE__;
	if (!Recursive.m_Files.Exists(FPath::ConstructFilename("tex/a.dat")))
		return __LINE__;
	if (!Recursive.m_Files.Exists(FPath::ConstructFilename("tex/nested/b.dat")))
		return __LINE__;
	if (!Recursive.m_Directories.Exists(FPath::ConstructDirectory("tex/")))
		return __LINE__;
	if (!Recursive.m_Directories.Exists(FPath::ConstructDirectory("tex/nested/")))
		return __LINE__;

	if (FVirtualFileSystem::UnmountAll() != 1)
		return __LINE__;
	FFileSystem::DeleteFile(ZipPath);
	return 0;
}
F_UNITTEST_REGISTER("FVirtualFileSystem", "WalkArchiveMount", FUnitTest_VFS_WalkArchiveMount);

// ----------------------------------------------------------------
// Function:	FUnitTest_VFS_Write
// Description:	N/A
// ----------------------------------------------------------------
static int FUnitTest_VFS_Write()
{
	FVirtualFileSystem::UnmountAll();

	FGuid64 GuidWrite;
	FGuid64 GuidRead;
	GuidWrite.Generate();
	GuidRead.Generate();
	const FString DirWrite = GuidWrite.GetStringValue();
	const FString DirRead = GuidRead.GetStringValue();
	if (!FFileSystem::CreateDirectory(DirWrite) || !FFileSystem::CreateDirectory(DirRead))
		return __LINE__;
	if (!FFileSystem::CreateDirectory(DirWrite + "/folder"))
		return __LINE__;
	if (!WriteDiskFile(DirRead + "/input.bin", "read-only"))
		return __LINE__;

	FVirtualFileSystem::Mount("save", FPath::ConstructDirectory(DirWrite), true);
	FVirtualFileSystem::Mount("ro", FPath::ConstructDirectory(DirRead), false);

	const FString Contents = "saved-data";
	{
		auto Writer = FVirtualFileSystem::OpenWrite("save:/out.bin");
		if (!Writer.IsValid())
			return __LINE__;
		Writer->Write(Contents.GetPtr(), Contents.GetLength());
		Writer->Flush();
		Writer.Reset();
	}

	if (!ReaderEquals(FVirtualFileSystem::OpenRead("save:/out.bin").GetPtr(), Contents))
		return __LINE__;
	// A read-only mount must refuse writes
	if (FVirtualFileSystem::OpenWrite("ro:/nope.bin").IsValid())
		return __LINE__;
	if (FVirtualFileSystem::DeleteFile("ro:/input.bin"))
		return __LINE__;
	if (!FVirtualFileSystem::FileExists("ro:/input.bin"))
		return __LINE__;
	if (!FVirtualFileSystem::DeleteFile("save:/out.bin"))
		return __LINE__;
	if (FVirtualFileSystem::FileExists("save:/out.bin"))
		return __LINE__;
	if (FVirtualFileSystem::DeleteFile("save:/folder"))
		return __LINE__;
	if (!FFileSystem::DirectoryExists(DirWrite + "/folder"))
		return __LINE__;

	if (FVirtualFileSystem::UnmountAll() != 2)
		return __LINE__;
	FFileSystem::DeleteFile(DirRead + "/input.bin");
	FFileSystem::DeleteDirectory(DirWrite + "/folder");
	FFileSystem::DeleteDirectory(DirWrite);
	FFileSystem::DeleteDirectory(DirRead);
	return 0;
}
F_UNITTEST_REGISTER("FVirtualFileSystem", "Write", FUnitTest_VFS_Write);

// ----------------------------------------------------------------
// Function:	FUnitTest_VFS_MemoryMount
// Description:	N/A
// ----------------------------------------------------------------
static int FUnitTest_VFS_MemoryMount()
{
	FVirtualFileSystem::UnmountAll();

	if (!FVirtualFileSystem::MountRAM())
		return __LINE__;
	if (!FVirtualFileSystem::DirectoryExists("ram:") || !FVirtualFileSystem::DirectoryExists("ram:/"))
		return __LINE__;

	FArray<FVirtualFileSystem::LMountInfo> MountInfos;
	FVirtualFileSystem::EnumerateMounts(MountInfos);
	if (MountInfos.GetNum() != 1 || MountInfos[0].m_Drive != "ram" || !MountInfos[0].m_bWritable || MountInfos[0].m_Description != "RAM drive")
		return __LINE__;

	{
		auto Writer = FVirtualFileSystem::OpenWrite("ram:/root.txt");
		if (!Writer.IsValid())
			return __LINE__;
		Writer->Write("root", 4);
		Writer->Flush();
	}
	{
		auto Writer = FVirtualFileSystem::OpenWrite("ram:/folder/file.txt");
		if (!Writer.IsValid())
			return __LINE__;
		Writer->Write("first", 5);
		Writer->Flush();
	}
	{
		auto Writer = FVirtualFileSystem::OpenWrite("ram:/folder/nested/file.txt");
		if (!Writer.IsValid())
			return __LINE__;
		Writer->Write("nested", 6);
		Writer->Flush();
	}
	{
		auto Writer = FVirtualFileSystem::OpenWrite("ram:/empty.txt");
		if (!Writer.IsValid())
			return __LINE__;
		Writer->Flush();
	}

	if (!FVirtualFileSystem::DirectoryExists("ram:/folder/") || FVirtualFileSystem::DirectoryExists("ram:/file.txt"))
		return __LINE__;

	FFileInfo FirstInfo;
	if (!FVirtualFileSystem::GetFileInfo("ram:/folder/file.txt", FirstInfo) || !FirstInfo.IsFile() || FirstInfo.m_Size != 5 || FirstInfo.m_ChangeId == 0)
		return __LINE__;
	FFileInfo EmptyInfo;
	if (!FVirtualFileSystem::GetFileInfo("ram:/empty.txt", EmptyInfo) || !EmptyInfo.IsFile() || EmptyInfo.m_Size != 0 || EmptyInfo.m_ChangeId == 0)
		return __LINE__;

	auto FirstReader = FVirtualFileSystem::OpenRead("ram:/folder/file.txt");
	if (!FirstReader.IsValid())
		return __LINE__;
	{
		auto Writer = FVirtualFileSystem::OpenWrite("ram:/folder/file.txt");
		if (!Writer.IsValid())
			return __LINE__;
		Writer->Write("second", 6);
		Writer->Flush();
	}

	FFileInfo SecondInfo;
	if (!FVirtualFileSystem::GetFileInfo("ram:/folder/file.txt", SecondInfo) || SecondInfo.m_Size != 6 || SecondInfo.m_ChangeId == FirstInfo.m_ChangeId)
		return __LINE__;
	if (!ReaderEquals(FirstReader.GetPtr(), "first"))
		return __LINE__;
	if (!ReaderEquals(FVirtualFileSystem::OpenRead("ram:/folder/file.txt").GetPtr(), "second"))
		return __LINE__;

	FWalkCollector NonRecursive;
	if (!FVirtualFileSystem::Walk("ram:/", "*.txt", false, NonRecursive))
		return __LINE__;
	if (!NonRecursive.m_Files.Exists(FPath::ConstructFilename("root.txt")) || NonRecursive.m_Files.Exists(FPath::ConstructFilename("folder/file.txt")) || !NonRecursive.m_Directories.Exists(FPath::ConstructDirectory("folder/")))
		return __LINE__;

	FWalkCollector Recursive;
	if (!FVirtualFileSystem::Walk("ram:/", "*.txt", true, Recursive))
		return __LINE__;
	if (!Recursive.m_Files.Exists(FPath::ConstructFilename("root.txt")) || !Recursive.m_Files.Exists(FPath::ConstructFilename("folder/file.txt")))
		return __LINE__;
	if (FVirtualFileSystem::Walk("ram:/missing/", "*.txt", true, Recursive))
		return __LINE__;

	FWalkSequenceCollector Sequence;
	if (!FVirtualFileSystem::Walk("ram:/", "*.txt", true, Sequence))
		return __LINE__;
	static constexpr const char* EXPECTED_EVENTS[] =
	{
		"file empty.txt",
		"file root.txt",
		"enter folder/",
		"file folder/file.txt",
		"enter folder/nested/",
		"file folder/nested/file.txt",
		"leave folder/nested/",
		"leave folder/"
	};
	if (Sequence.m_Events.GetNum() != F_ARRAY_LENGTH(EXPECTED_EVENTS))
		return __LINE__;
	for (int iEvent = 0; iEvent < Sequence.m_Events.GetNum(); iEvent++)
	{
		if (Sequence.m_Events[iEvent] != EXPECTED_EVENTS[iEvent])
			return __LINE__;
	}

	FWalkSequenceCollector FolderSequence;
	if (!FVirtualFileSystem::Walk("ram:/folder/", "*.txt", false, FolderSequence))
		return __LINE__;
	static constexpr const char* EXPECTED_FOLDER_EVENTS[] =
	{
		"file file.txt",
		"enter nested/",
		"leave nested/"
	};
	if (FolderSequence.m_Events.GetNum() != F_ARRAY_LENGTH(EXPECTED_FOLDER_EVENTS))
		return __LINE__;
	for (int iEvent = 0; iEvent < FolderSequence.m_Events.GetNum(); iEvent++)
	{
		if (FolderSequence.m_Events[iEvent] != EXPECTED_FOLDER_EVENTS[iEvent])
			return __LINE__;
	}

	{
		FThreadPool Pool("MemoryMountTest", 2);
		std::atomic<bool> bSucceeded(true);
		const FJobHandle hWriter = Pool.Schedule([&bSucceeded]()
		{
			for (int i = 0; i < 256; i++)
			{
				const FString Value = FStringFormat("%i", i);
				FUniquePtr<FWriter> Writer = FVirtualFileSystem::OpenWrite("ram:/concurrent.txt");
				if (!Writer.IsValid() || Writer->Write(Value.GetPtr(), Value.GetLength()) != Value.GetLength())
				{
					bSucceeded = false;
					return;
				}
				Writer->Flush();
			}
		});
		const FJobHandle hReader = Pool.Schedule([&bSucceeded]()
		{
			for (int i = 0; i < 256; i++)
			{
				const FUniquePtr<FReader> Reader = FVirtualFileSystem::OpenRead("ram:/root.txt");
				if (!Reader.IsValid() || !ReaderEquals(Reader.GetPtr(), "root"))
				{
					bSucceeded = false;
					return;
				}
			}
		});
		Pool.WaitJob(hWriter);
		Pool.WaitJob(hReader);
		if (!bSucceeded)
			return __LINE__;
	}

	if (!FVirtualFileSystem::DeleteFile("ram:/folder/nested/file.txt") || FVirtualFileSystem::FileExists("ram:/folder/nested/file.txt"))
		return __LINE__;
	if (!FVirtualFileSystem::DeleteFile("ram:/folder/file.txt") || FVirtualFileSystem::FileExists("ram:/folder/file.txt") || FVirtualFileSystem::DirectoryExists("ram:/folder/"))
		return __LINE__;

	auto DetachedWriter = FVirtualFileSystem::OpenWrite("ram:/detached.txt");
	if (!DetachedWriter.IsValid())
		return __LINE__;

	if (FVirtualFileSystem::UnmountAll() != 1)
		return __LINE__;
	DetachedWriter->Write("detached", 8);
	DetachedWriter->Flush();
	DetachedWriter.Reset();
	if (FVirtualFileSystem::FileExists("ram:/root.txt"))
		return __LINE__;

	return 0;
}
F_UNITTEST_REGISTER("FVirtualFileSystem", "MemoryMount", FUnitTest_VFS_MemoryMount);

// ----------------------------------------------------------------
// Function:	FUnitTest_VFS_MemoryMountDrive
// Description:	N/A
// ----------------------------------------------------------------
static int FUnitTest_VFS_MemoryMountDrive()
{
	FVirtualFileSystem::UnmountAll();

	if (!FVirtualFileSystem::MountRAM("generated"))
		return __LINE__;

	{
		auto Writer = FVirtualFileSystem::OpenWrite("generated:/test.txt");
		if (!Writer.IsValid())
			return __LINE__;
		Writer->Write("generated", 9);
		Writer->Flush();
	}

	if (!ReaderEquals(FVirtualFileSystem::OpenRead("generated:/test.txt").GetPtr(), "generated"))
		return __LINE__;

	FArray<FVirtualFileSystem::LMountInfo> MountInfos;
	FVirtualFileSystem::EnumerateMounts(MountInfos);
	if (MountInfos.GetNum() != 1 || MountInfos[0].m_Drive != "generated" || !MountInfos[0].m_bWritable || MountInfos[0].m_Description != "RAM drive")
		return __LINE__;

	if (!FVirtualFileSystem::MountRAM(""))
		return __LINE__;

	const bool bOpenedEmptyPath = FVirtualFileSystem::OpenWrite("").IsValid();
	return FVirtualFileSystem::UnmountAll() == 2 && !bOpenedEmptyPath ? 0 : __LINE__;
}
F_UNITTEST_REGISTER("FVirtualFileSystem", "MemoryMountDrive", FUnitTest_VFS_MemoryMountDrive);

// ----------------------------------------------------------------
// Function:	FUnitTest_VFS_MountSave
// Description:	N/A
// ----------------------------------------------------------------
static int FUnitTest_VFS_MountSave()
{
	FVirtualFileSystem::UnmountAll();

	FGuid64 Guid;
	Guid.Generate();
	const FString AppName = FStringFormat("aamp-unittest-%s", Guid.GetStringValue().GetPtr());
	const FPath SaveDirectory = FPlatform::GetUserPreferenceDirectory("", AppName);

	if (!FVirtualFileSystem::MountSave("", AppName))
		return __LINE__;

	const FString Contents = "preferences";
	{
		auto Writer = FVirtualFileSystem::OpenWrite("save:/test.dat");
		if (!Writer.IsValid())
			return __LINE__;
		Writer->Write(Contents.GetPtr(), Contents.GetLength());
		Writer->Flush();
		Writer.Reset();
	}

	if (!ReaderEquals(FVirtualFileSystem::OpenRead("save:/test.dat").GetPtr(), Contents))
		return __LINE__;

	// Read-only mount reads the same files but does not write
	if (FVirtualFileSystem::UnmountAll() != 1)
		return __LINE__;
	if (!FVirtualFileSystem::MountSave("", AppName, true))
		return __LINE__;
	if (!ReaderEquals(FVirtualFileSystem::OpenRead("save:/test.dat").GetPtr(), Contents))
		return __LINE__;
	if (FVirtualFileSystem::OpenWrite("save:/test.dat").IsValid())
		return __LINE__;

	if (FVirtualFileSystem::UnmountAll() != 1)
		return __LINE__;
	FFileSystem::DeleteFile(SaveDirectory + FPath::ConstructFilename("test.dat"));
	FFileSystem::DeleteDirectory(SaveDirectory);
	return 0;
}
F_UNITTEST_REGISTER_FLAGS("FVirtualFileSystem", "MountSave", FUnitTest_VFS_MountSave, F_UNITTEST_FLAG_NON_HERMETIC);

// ----------------------------------------------------------------
// Function:	FUnitTest_VFS_AbsolutePassthrough
// Description:	N/A
// ----------------------------------------------------------------
static int FUnitTest_VFS_AbsolutePassthrough()
{
	FVirtualFileSystem::UnmountAll();

	FGuid64 Guid;
	Guid.Generate();
	const FString DirName = Guid.GetStringValue();
	if (!FFileSystem::CreateDirectory(DirName))
		return __LINE__;

	const FString FilePath = DirName + "/abs.txt";
	const FString Contents = "absolute";
	if (!WriteDiskFile(FilePath, Contents))
		return __LINE__;

	const FPath Absolute = FFileSystem::GetCurrentDirectory() + FPath::ConstructFilename(FilePath);

	// Absolute paths open directly regardless of mounts
	if (!ReaderEquals(FVirtualFileSystem::OpenRead(Absolute).GetPtr(), Contents))
		return __LINE__;
	// A single-letter drive is treated as an OS path, never a virtual drive
	if (FVirtualFileSystem::OpenRead("z:/no-such-file.bin").IsValid())
		return __LINE__;

	if (FVirtualFileSystem::UnmountAll() != 0)
		return __LINE__;
	FFileSystem::DeleteFile(FilePath);
	FFileSystem::DeleteDirectory(DirName);
	return 0;
}
F_UNITTEST_REGISTER("FVirtualFileSystem", "AbsolutePassthrough", FUnitTest_VFS_AbsolutePassthrough);

// ----------------------------------------------------------------
// In-memory backend data for the custom-mount test
// ----------------------------------------------------------------
static constexpr char TEST_MOUNT_DATA[] = "in-memory-container";

// ----------------------------------------------------------------
// Class:		FTestMount
// Description:	A custom FMount backed by a single in-memory file
// ----------------------------------------------------------------
class FTestMount final : public FMount
{
public:
	virtual FUniquePtr<FReader> OpenRead(const FPath& RelativePath) override final
	{
		if (RelativePath.GetPosixString() == "mem.txt")
			return FUniquePtr<FReader>(new FMemoryReader(TEST_MOUNT_DATA, fint(sizeof(TEST_MOUNT_DATA) - 1), "mem.txt"));

		return nullptr;
	}

	virtual bool Walk(const FPath& BasePath, const FString& Pattern, bool, FFileSystemWalker& rWalker) const override final
	{
		if (!BasePath.IsEmpty())
			return false;

		if (FStringTools::MatchWildcards("mem.txt", Pattern.GetPtr()))
			rWalker.OnWalkFile(BasePath, FPath::ConstructFilename("mem.txt"));

		return true;
	}

	virtual bool GetFileInfo(const FPath& RelativePath, FFileInfo& rInfo) const override final
	{
		if (RelativePath.IsEmpty())
		{
			rInfo = FFileInfo();
			rInfo.m_Type = FFileInfo::DIRECTORY;
			return true;
		}

		if (RelativePath.GetPosixString() != "mem.txt")
			return false;

		rInfo.m_Type = FFileInfo::FILE;
		rInfo.m_Size = fint(sizeof(TEST_MOUNT_DATA) - 1);
		rInfo.m_ModifiedTime = 42;
		rInfo.m_ChangeId = 0x1234;

		return true;
	}
	// Returns a description of this test mount
	virtual FString GetDescription() const override final { return "custom"; }

};

// ----------------------------------------------------------------
// Function:	FUnitTest_VFS_CustomMount
// Description:	N/A
// ----------------------------------------------------------------
static int FUnitTest_VFS_CustomMount()
{
	FVirtualFileSystem::UnmountAll();

	const FString Expected(TEST_MOUNT_DATA, int(sizeof(TEST_MOUNT_DATA) - 1));

	if (!FVirtualFileSystem::Mount("data", FUniquePtr<FMount>(new FTestMount)))
		return __LINE__;

	if (!ReaderEquals(FVirtualFileSystem::OpenRead("data:/mem.txt").GetPtr(), Expected))
		return __LINE__;
	if (!FVirtualFileSystem::FileExists("data:/mem.txt"))
		return __LINE__;

	const FUniqueArray<FPath> Files = FVirtualFileSystem::CollectFiles("data:/*.txt");
	if (Files.GetNum() != 1 || Files[0] != FPath::ConstructFilename("data:/mem.txt"))
		return __LINE__;

	// A custom mount on top of a directory overrides it (last-mounted wins)
	FGuid64 Guid;
	Guid.Generate();
	const FString DirName = Guid.GetStringValue();
	if (!FFileSystem::CreateDirectory(DirName))
		return __LINE__;
	const FString FilePath = DirName + "/mem.txt";
	if (!WriteDiskFile(FilePath, "on-disk"))
		return __LINE__;

	if (FVirtualFileSystem::UnmountAll() != 1)
		return __LINE__;
	FVirtualFileSystem::Mount("data", FPath::ConstructDirectory(DirName), false);
	FVirtualFileSystem::Mount("data", FUniquePtr<FMount>(new FTestMount));

	if (!ReaderEquals(FVirtualFileSystem::OpenRead("data:/mem.txt").GetPtr(), Expected))
		return __LINE__;

	if (FVirtualFileSystem::UnmountAll() != 2)
		return __LINE__;
	FFileSystem::DeleteFile(FilePath);
	FFileSystem::DeleteDirectory(DirName);
	return 0;
}
F_UNITTEST_REGISTER("FVirtualFileSystem", "CustomMount", FUnitTest_VFS_CustomMount);

// ----------------------------------------------------------------
// Function:	FUnitTest_VFS_EnumerateMounts
// Description:	N/A
// ----------------------------------------------------------------
static int FUnitTest_VFS_EnumerateMounts()
{
	FVirtualFileSystem::UnmountAll();

	FGuid64 Guid;
	Guid.Generate();
	const FPath Directory = FPath::ConstructDirectory(Guid.GetStringValue());
	if (!FFileSystem::CreateDirectory(Directory))
		return __LINE__;

	if (!FVirtualFileSystem::Mount("data", Directory, true))
		return __LINE__;
	if (!FVirtualFileSystem::Mount("data", FUniquePtr<FMount>(new FTestMount)))
		return __LINE__;

	FArray<FVirtualFileSystem::LMountInfo> MountInfos;
	FVirtualFileSystem::EnumerateMounts(MountInfos);
	if (MountInfos.GetNum() != 2)
		return __LINE__;
	if (MountInfos[0].m_Drive != "data" || !MountInfos[0].m_bWritable || MountInfos[0].m_Description != FStringFormat("directory %s", Directory.GetPtr()))
		return __LINE__;
	if (MountInfos[1].m_Drive != "data" || MountInfos[1].m_bWritable || MountInfos[1].m_Description != "custom")
		return __LINE__;

	if (FVirtualFileSystem::UnmountAll() != 2)
		return __LINE__;
	FFileSystem::DeleteDirectory(Directory);
	return 0;
}
F_UNITTEST_REGISTER("FVirtualFileSystem", "EnumerateMounts", FUnitTest_VFS_EnumerateMounts);

// ----------------------------------------------------------------
// Function:	FUnitTest_VFS_FileInfoOverlay
// Description:	N/A
// ----------------------------------------------------------------
static int FUnitTest_VFS_FileInfoOverlay()
{
	FVirtualFileSystem::UnmountAll();

	FGuid64 Guid;
	Guid.Generate();
	const FString DirName = Guid.GetStringValue();
	if (!FFileSystem::CreateDirectory(DirName))
		return __LINE__;

	const FString FilePath = DirName + "/mem.txt";
	if (!WriteDiskFile(FilePath, "disk"))
		return __LINE__;

	FVirtualFileSystem::Mount("data", FPath::ConstructDirectory(DirName), false);

	FFileInfo DiskInfo;
	if (!FVirtualFileSystem::GetFileInfo("data:/mem.txt", DiskInfo))
		return __LINE__;
	if (!DiskInfo.IsFile() || DiskInfo.m_Size != 4 || DiskInfo.m_ChangeId == 0)
		return __LINE__;

	FVirtualFileSystem::Mount("data", FUniquePtr<FMount>(new FTestMount));

	FFileInfo ContainerInfo;
	if (!FVirtualFileSystem::GetFileInfo("data:/mem.txt", ContainerInfo))
		return __LINE__;
	if (!ContainerInfo.IsFile() || ContainerInfo.m_Size != fint(sizeof(TEST_MOUNT_DATA) - 1))
		return __LINE__;
	if (ContainerInfo.m_ModifiedTime != 42 || ContainerInfo.m_ChangeId != 0x1234)
		return __LINE__;
	if (FVirtualFileSystem::GetFileInfo("data:/missing.txt", ContainerInfo))
		return __LINE__;

	if (FVirtualFileSystem::UnmountAll() != 2)
		return __LINE__;
	FFileSystem::DeleteFile(FilePath);
	FFileSystem::DeleteDirectory(DirName);
	return 0;
}
F_UNITTEST_REGISTER("FVirtualFileSystem", "FileInfoOverlay", FUnitTest_VFS_FileInfoOverlay);

// ----------------------------------------------------------------
// Function:	FUnitTest_VFS_GetPhysicalPath
// Description:	N/A
// ----------------------------------------------------------------
static int FUnitTest_VFS_GetPhysicalPath()
{
	FVirtualFileSystem::UnmountAll();

	FGuid64 GuidWrite;
	FGuid64 GuidRead;
	GuidWrite.Generate();
	GuidRead.Generate();
	const FString DirWrite = GuidWrite.GetStringValue();
	const FString DirRead = GuidRead.GetStringValue();
	if (!FFileSystem::CreateDirectory(DirWrite) || !FFileSystem::CreateDirectory(DirRead))
		return __LINE__;
	if (!WriteDiskFile(DirWrite + "/both.txt", "write") || !WriteDiskFile(DirRead + "/both.txt", "read"))
		return __LINE__;
	if (!WriteDiskFile(DirWrite + "/write.txt", "write"))
		return __LINE__;

	const FPath WriteRoot = FPath::ConstructDirectory(DirWrite);
	const FPath ReadRoot = FPath::ConstructDirectory(DirRead);
	FVirtualFileSystem::Mount("data", WriteRoot, true);
	FVirtualFileSystem::Mount("data", ReadRoot, false);
	FVirtualFileSystem::Mount("ro", ReadRoot, false);
	FVirtualFileSystem::Mount("mem", FUniquePtr<FMount>(new FTestMount));

	int Result = 0;
	FPath Physical;

	// Existing files resolve in the topmost mount
	if (!FVirtualFileSystem::GetPhysicalPath("data:/both.txt", Physical) || Physical != ReadRoot + FPath::ConstructFilename("both.txt"))
		Result = __LINE__;
	else if (!FVirtualFileSystem::GetPhysicalPath("data:/write.txt", Physical) || Physical != WriteRoot + FPath::ConstructFilename("write.txt"))
		Result = __LINE__;
	// Missing paths resolve in the writable mount
	else if (!FVirtualFileSystem::GetPhysicalPath("data:/sub/new.txt", Physical) || Physical != WriteRoot + FPath::ConstructFilename("sub/new.txt"))
		Result = __LINE__;
	else if (!FVirtualFileSystem::GetPhysicalPath("data:/sub/", Physical) || Physical != WriteRoot + FPath::ConstructDirectory("sub/") || !Physical.IsDirectoryPath())
		Result = __LINE__;
	// No writable mount
	else if (FVirtualFileSystem::GetPhysicalPath("ro:/missing.txt", Physical))
		Result = __LINE__;
	// Backend not on disk
	else if (FVirtualFileSystem::GetPhysicalPath("mem:/mem.txt", Physical))
		Result = __LINE__;
	else if (FVirtualFileSystem::GetPhysicalPath("data:/../escaped.txt", Physical))
		Result = __LINE__;
	else if (FVirtualFileSystem::GetPhysicalPath("nodrive:/file.txt", Physical))
		Result = __LINE__;
	// Drive-less paths fall back to disk
	else if (!FVirtualFileSystem::GetPhysicalPath("missing.txt", Physical) || Physical != FPath::ConstructFilename("missing.txt"))
		Result = __LINE__;

	FVirtualFileSystem::UnmountAll();
	FFileSystem::DeleteFile(DirWrite + "/both.txt");
	FFileSystem::DeleteFile(DirWrite + "/write.txt");
	FFileSystem::DeleteFile(DirRead + "/both.txt");
	FFileSystem::DeleteDirectory(DirWrite);
	FFileSystem::DeleteDirectory(DirRead);
	return Result;
}
F_UNITTEST_REGISTER("FVirtualFileSystem", "GetPhysicalPath", FUnitTest_VFS_GetPhysicalPath);
