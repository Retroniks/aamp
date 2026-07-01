// ----------------------------------------------------------------
// File: unittest_virtualfs.cpp
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#include <framework/base/types/guid.h>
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
	const FFileHandle hFile = FFileSystem::FileOpen(Path, FFileSystem::LOpenMode::WRITE);
	if (hFile == F_FILE_INVALID_HANDLE)
		return false;

	FFileSystem::FileWrite(hFile, Contents.GetPtr(), Contents.GetLength());
	FFileSystem::FileClose(hFile);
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
// Function:	FUnitTest_VFS_DefaultDriveAndDisk
// Description:	N/A
// ----------------------------------------------------------------
static int FUnitTest_VFS_DefaultDriveAndDisk()
{
	FVirtualFileSystem::UnmountAll();

	FGuid64 Guid;
	Guid.Generate();
	const FString DirName = Guid.GetStringValue();
	if (!FFileSystem::DirectoryCreate(DirName))
		return __LINE__;

	const FString FilePath = DirName + "/hello.txt";
	const FString Contents = "default-drive";
	if (!WriteDiskFile(FilePath, Contents))
		return __LINE__;

	FVirtualFileSystem::Mount("", FPath::ConstructDirectory(DirName), false);

	auto Reader = FVirtualFileSystem::Open("hello.txt");
	if (!ReaderEquals(Reader.GetPtr(), Contents))
		return __LINE__;

	if (FVirtualFileSystem::Open("does-not-exist.bin").IsValid())
		return __LINE__;
	if (!FVirtualFileSystem::FileExist("hello.txt"))
		return __LINE__;

	if (FVirtualFileSystem::UnmountAll() != 1)
		return __LINE__;
	Reader.Reset();
	FFileSystem::FileDelete(FilePath);
	FFileSystem::DirectoryDelete(DirName);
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
	if (!FFileSystem::DirectoryCreate(DirName))
		return __LINE__;

	const FString FilePath = DirName + "/foo.txt";
	const FString Contents = "data-drive";
	if (!WriteDiskFile(FilePath, Contents))
		return __LINE__;

	FVirtualFileSystem::Mount("data", FPath::ConstructDirectory(DirName), false);

	if (!ReaderEquals(FVirtualFileSystem::Open("data:/foo.txt").GetPtr(), Contents))
		return __LINE__;
	// A drive-less lookup must not resolve through the data drive
	if (FVirtualFileSystem::Open("foo.txt").IsValid())
		return __LINE__;
	// A different drive name must not match
	if (FVirtualFileSystem::Open("database:/foo.txt").IsValid())
		return __LINE__;

	if (FVirtualFileSystem::UnmountAll() != 1)
		return __LINE__;
	FFileSystem::FileDelete(FilePath);
	FFileSystem::DirectoryDelete(DirName);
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

	if (!FFileSystem::DirectoryCreate(BaseDir) || !FFileSystem::DirectoryCreate(MountDir))
		Result = __LINE__;
	else if (!WriteDiskFile(OutsideReadFile, "outside"))
		Result = __LINE__;
	else if (!FVirtualFileSystem::Mount("data", FPath::ConstructDirectory(MountDir), true))
		Result = __LINE__;
	else if (FVirtualFileSystem::Open("data:/../outside.txt").IsValid())
		Result = __LINE__;
	else if (FVirtualFileSystem::FileExist("data:/../outside.txt"))
		Result = __LINE__;
	else if (FVirtualFileSystem::OpenWrite("data:/../escaped.txt").IsValid())
		Result = __LINE__;

	FVirtualFileSystem::UnmountAll();
	FFileSystem::FileDelete(OutsideReadFile);
	FFileSystem::FileDelete(OutsideWriteFile);
	FFileSystem::DirectoryDelete(MountDir);
	FFileSystem::DirectoryDelete(BaseDir);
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
	if (!FFileSystem::DirectoryCreate(Dir0) || !FFileSystem::DirectoryCreate(Dir1))
		return __LINE__;

	const FString File0 = Dir0 + "/a.txt";
	const FString File1 = Dir1 + "/a.txt";
	if (!WriteDiskFile(File0, "base") || !WriteDiskFile(File1, "patch"))
		return __LINE__;

	// Mount base first then patch on top: last-mounted wins
	FVirtualFileSystem::Mount("data", FPath::ConstructDirectory(Dir0), false);
	FVirtualFileSystem::Mount("data", FPath::ConstructDirectory(Dir1), false);

	{
		FUniquePtr<FReader> Reader = FVirtualFileSystem::Open("data:/a.txt");
		if (!ReaderEquals(Reader.GetPtr(), "patch"))
			return __LINE__;
		if (Reader->GetSourceName() != FStaticString("data:/a.txt"))
			return __LINE__;
	}

	if (FVirtualFileSystem::UnmountAll() != 2)
		return __LINE__;
	FFileSystem::FileDelete(File0);
	FFileSystem::FileDelete(File1);
	FFileSystem::DirectoryDelete(Dir0);
	FFileSystem::DirectoryDelete(Dir1);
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
		FUniquePtr<FReader> Reader = FVirtualFileSystem::Open("data:/tex/x.dat");
		if (!ReaderEquals(Reader.GetPtr(), Contents))
			return __LINE__;
		if (Reader->GetSourceName() != FStaticString("data:/tex/x.dat"))
			return __LINE__;
	}

	FFileInfo Info;
	if (!FVirtualFileSystem::GetFileInfo("data:/tex/x.dat", Info))
		return __LINE__;
	if (Info.m_Size != Contents.GetLength() || Info.m_ChangeId == 0)
		return __LINE__;
	if (FVirtualFileSystem::GetFileInfo("data:/tex/missing.dat", Info))
		return __LINE__;
	if (FVirtualFileSystem::FileDelete("data:/tex/x.dat"))
		return __LINE__;
	if (!FVirtualFileSystem::FileExist("data:/tex/x.dat"))
		return __LINE__;

	{
		FThreadLogger Logger(FThreadLogger::SUPRESS_WARNING);
		FScopeLogger ScopeLogger(&Logger);
		if (FVirtualFileSystem::Open("data:/tex/missing.dat").IsValid())
			return __LINE__;
		if (Logger.GetNumWarnings() != 1)
			return __LINE__;
	}

	if (FVirtualFileSystem::UnmountAll() != 1)
		return __LINE__;
	FFileSystem::FileDelete(ZipPath);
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
	if (!FFileSystem::DirectoryCreate(DirName))
		return __LINE__;

	const FString FileA = DirName + "/a.ui";
	const FString FileB = DirName + "/b.ui";
	if (!WriteDiskFile(FileA, "aaa") || !WriteDiskFile(FileB, "bbb"))
		return __LINE__;

	FVirtualFileSystem::Mount("data", FPath::ConstructDirectory(DirName), false);

	const FUniqueArray<FString> Files = FVirtualFileSystem::Collect("data:/*.ui");
	if (Files.GetNum() != 2)
		return __LINE__;

	// Each collected path must round-trip back into Open
	for (const FString& rName : Files)
	{
		if (!FVirtualFileSystem::Open(rName).IsValid())
			return __LINE__;
	}

	if (FVirtualFileSystem::UnmountAll() != 1)
		return __LINE__;
	FFileSystem::FileDelete(FileA);
	FFileSystem::FileDelete(FileB);
	FFileSystem::DirectoryDelete(DirName);
	return 0;
}
F_UNITTEST_REGISTER("FVirtualFileSystem", "CollectRoundTrip", FUnitTest_VFS_CollectRoundTrip);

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
	if (!FFileSystem::DirectoryCreate(DirWrite) || !FFileSystem::DirectoryCreate(DirRead))
		return __LINE__;
	if (!FFileSystem::DirectoryCreate(DirWrite + "/folder"))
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

	if (!ReaderEquals(FVirtualFileSystem::Open("save:/out.bin").GetPtr(), Contents))
		return __LINE__;
	// A read-only mount must refuse writes
	if (FVirtualFileSystem::OpenWrite("ro:/nope.bin").IsValid())
		return __LINE__;
	if (FVirtualFileSystem::FileDelete("ro:/input.bin"))
		return __LINE__;
	if (!FVirtualFileSystem::FileExist("ro:/input.bin"))
		return __LINE__;
	if (!FVirtualFileSystem::FileDelete("save:/out.bin"))
		return __LINE__;
	if (FVirtualFileSystem::FileExist("save:/out.bin"))
		return __LINE__;
	if (FVirtualFileSystem::FileDelete("save:/folder"))
		return __LINE__;
	if (!FFileSystem::DirectoryExists(DirWrite + "/folder"))
		return __LINE__;

	if (FVirtualFileSystem::UnmountAll() != 2)
		return __LINE__;
	FFileSystem::FileDelete(DirRead + "/input.bin");
	FFileSystem::DirectoryDelete(DirWrite + "/folder");
	FFileSystem::DirectoryDelete(DirWrite);
	FFileSystem::DirectoryDelete(DirRead);
	return 0;
}
F_UNITTEST_REGISTER("FVirtualFileSystem", "Write", FUnitTest_VFS_Write);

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
		auto Writer = FVirtualFileSystem::OpenWrite("save:/test.upf");
		if (!Writer.IsValid())
			return __LINE__;
		Writer->Write(Contents.GetPtr(), Contents.GetLength());
		Writer->Flush();
		Writer.Reset();
	}

	if (!ReaderEquals(FVirtualFileSystem::Open("save:/test.upf").GetPtr(), Contents))
		return __LINE__;

	if (FVirtualFileSystem::UnmountAll() != 1)
		return __LINE__;
	FFileSystem::FileDelete(SaveDirectory + FPath::ConstructFilename("test.upf"));
	FFileSystem::DirectoryDelete(SaveDirectory);
	return 0;
}
F_UNITTEST_REGISTER("FVirtualFileSystem", "MountSave", FUnitTest_VFS_MountSave);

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
	if (!FFileSystem::DirectoryCreate(DirName))
		return __LINE__;

	const FString FilePath = DirName + "/abs.txt";
	const FString Contents = "absolute";
	if (!WriteDiskFile(FilePath, Contents))
		return __LINE__;

	const FPath Absolute = FFileSystem::DirectoryGetCurrent() + FPath::ConstructFilename(FilePath);

	// Absolute paths open directly regardless of mounts
	if (!ReaderEquals(FVirtualFileSystem::Open(Absolute).GetPtr(), Contents))
		return __LINE__;
	// A single-letter drive is treated as an OS path, never a virtual drive
	if (FVirtualFileSystem::Open("z:/no-such-file.bin").IsValid())
		return __LINE__;

	if (FVirtualFileSystem::UnmountAll() != 0)
		return __LINE__;
	FFileSystem::FileDelete(FilePath);
	FFileSystem::DirectoryDelete(DirName);
	return 0;
}
F_UNITTEST_REGISTER("FVirtualFileSystem", "AbsolutePassthrough", FUnitTest_VFS_AbsolutePassthrough);

// ----------------------------------------------------------------
// In-memory backend data for the custom-mount test
// ----------------------------------------------------------------
static const char s_TestMountData[] = "in-memory-container";

// ----------------------------------------------------------------
// Class:		LTestMount
// Description:	A custom FMount backed by a single in-memory file
// ----------------------------------------------------------------
class LTestMount final : public FMount
{
public:
	virtual FUniquePtr<FReader> Open(const FPath& RelativePath) override final
	{
		if (RelativePath.GetPosixString() == "mem.txt")
			return FUniquePtr<FReader>(new FMemoryReader(s_TestMountData, fint(sizeof(s_TestMountData) - 1), "mem.txt"));

		return nullptr;
	}

	virtual bool Exists(const FPath& RelativePath) const override final
	{
		return RelativePath.GetPosixString() == "mem.txt";
	}

	virtual bool GetFileInfo(const FPath& RelativePath, FFileInfo& rInfo) const override final
	{
		if (!Exists(RelativePath))
			return false;

		rInfo.m_Size = fint(sizeof(s_TestMountData) - 1);
		rInfo.m_ModifiedTime = 42;
		rInfo.m_ChangeId = 0x1234;
		return true;
	}

	virtual void Collect(const FString& Pattern, FUniqueArray<FString>& rResults) const override final
	{
		if (FStringTools::MatchWildcards("mem.txt", Pattern.GetPtr()))
			rResults.Insert(FString("mem.txt"));
	}
};

// ----------------------------------------------------------------
// Function:	FUnitTest_VFS_CustomMount
// Description:	N/A
// ----------------------------------------------------------------
static int FUnitTest_VFS_CustomMount()
{
	FVirtualFileSystem::UnmountAll();

	const FString Expected(s_TestMountData, int(sizeof(s_TestMountData) - 1));

	if (!FVirtualFileSystem::Mount("data", FUniquePtr<FMount>(new LTestMount)))
		return __LINE__;

	if (!ReaderEquals(FVirtualFileSystem::Open("data:/mem.txt").GetPtr(), Expected))
		return __LINE__;
	if (!FVirtualFileSystem::FileExist("data:/mem.txt"))
		return __LINE__;

	const FUniqueArray<FString> Files = FVirtualFileSystem::Collect("data:/*.txt");
	if (Files.GetNum() != 1 || Files[0] != FString("data:/mem.txt"))
		return __LINE__;

	// A custom mount on top of a directory overrides it (last-mounted wins)
	FGuid64 Guid;
	Guid.Generate();
	const FString DirName = Guid.GetStringValue();
	if (!FFileSystem::DirectoryCreate(DirName))
		return __LINE__;
	const FString FilePath = DirName + "/mem.txt";
	if (!WriteDiskFile(FilePath, "on-disk"))
		return __LINE__;

	if (FVirtualFileSystem::UnmountAll() != 1)
		return __LINE__;
	FVirtualFileSystem::Mount("data", FPath::ConstructDirectory(DirName), false);
	FVirtualFileSystem::Mount("data", FUniquePtr<FMount>(new LTestMount));

	if (!ReaderEquals(FVirtualFileSystem::Open("data:/mem.txt").GetPtr(), Expected))
		return __LINE__;

	if (FVirtualFileSystem::UnmountAll() != 2)
		return __LINE__;
	FFileSystem::FileDelete(FilePath);
	FFileSystem::DirectoryDelete(DirName);
	return 0;
}
F_UNITTEST_REGISTER("FVirtualFileSystem", "CustomMount", FUnitTest_VFS_CustomMount);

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
	if (!FFileSystem::DirectoryCreate(DirName))
		return __LINE__;

	const FString FilePath = DirName + "/mem.txt";
	if (!WriteDiskFile(FilePath, "disk"))
		return __LINE__;

	FVirtualFileSystem::Mount("data", FPath::ConstructDirectory(DirName), false);

	FFileInfo DiskInfo;
	if (!FVirtualFileSystem::GetFileInfo("data:/mem.txt", DiskInfo))
		return __LINE__;
	if (DiskInfo.m_Size != 4 || DiskInfo.m_ChangeId == 0)
		return __LINE__;

	FVirtualFileSystem::Mount("data", FUniquePtr<FMount>(new LTestMount));

	FFileInfo ContainerInfo;
	if (!FVirtualFileSystem::GetFileInfo("data:/mem.txt", ContainerInfo))
		return __LINE__;
	if (ContainerInfo.m_Size != fint(sizeof(s_TestMountData) - 1))
		return __LINE__;
	if (ContainerInfo.m_ModifiedTime != 42 || ContainerInfo.m_ChangeId != 0x1234)
		return __LINE__;
	if (FVirtualFileSystem::GetFileInfo("data:/missing.txt", ContainerInfo))
		return __LINE__;

	if (FVirtualFileSystem::UnmountAll() != 2)
		return __LINE__;
	FFileSystem::FileDelete(FilePath);
	FFileSystem::DirectoryDelete(DirName);
	return 0;
}
F_UNITTEST_REGISTER("FVirtualFileSystem", "FileInfoOverlay", FUnitTest_VFS_FileInfoOverlay);
