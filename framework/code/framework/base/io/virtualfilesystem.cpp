// ----------------------------------------------------------------
// File: virtualfilesystem.cpp
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#include <framework/base/platform/fileinfo.h>
#include <framework/base/platform/filesystem.h>
#include <framework/base/platform/platform.h>
#include <framework/base/container/array.h>
#include <framework/base/text/globpattern.h>
#include "archivemount.h"
#include "directorymount.h"
#include "virtualfilesystem.h"
#include "filestream.h"
#include "memorymount.h"
#include "stream.h"

// ----------------------------------------------------------------
// Class:		FVirtualReader
// Description:	Preserves the logical source name of a mounted reader
// ----------------------------------------------------------------
class FVirtualReader final : public FChainReader
{
public:
	// Construct from an owned backend reader
	FVirtualReader(FUniquePtr<FReader> Reader, const FString& SourceName);

	// Hash of the extension of the virtual source filename
	virtual uint32 GetFormatHash() const override { return m_FormatHash; }
	// Returns the virtual source name
	virtual FStaticString GetSourceName() const override { return m_SourceName.GetPtr(); }

private:
	FUniquePtr<FReader> m_Reader;
	FString m_SourceName;
	uint32 m_FormatHash;
};

// ----------------------------------------------------------------
// Function:	FVirtualReader
// Description:	N/A
// ----------------------------------------------------------------
FVirtualReader::FVirtualReader(FUniquePtr<FReader> Reader, const FString& SourceName)
	: FChainReader(Reader.GetPtr())
	, m_Reader(FMove(Reader))
	, m_SourceName(SourceName)
	, m_FormatHash(GetFormatFromFilename(SourceName.GetPtr()))
{
}

// ----------------------------------------------------------------
// Struct:		FMountEntry
// Description:	A backend mounted under a virtual drive
// ----------------------------------------------------------------
struct FMountEntry
{
	FString m_Drive;
	FUniquePtr<FMount> m_Mount;
};

// ----------------------------------------------------------------
// Function:	GetMounts
// Description:	Returns the static mount table
// ----------------------------------------------------------------
static FArray<FMountEntry>& GetMounts()
{
	static FArray<FMountEntry> s_Mounts;
	return s_Mounts;
}

// ----------------------------------------------------------------
// Function:	NormalizeDrive
// Description:	Strips a trailing colon or slash from a drive name
// ----------------------------------------------------------------
static FString NormalizeDrive(const FString& Drive)
{
	FString Result = Drive;
	while (Result.IsNonEmpty() && (Result.GetLast() == ':' || Result.GetLast() == '/'))
		Result.PopBack();

	return Result;
}

// ----------------------------------------------------------------
// Function:	SplitDrive
// Description:	Splits a virtual path into a drive and a mount-relative
//				remainder. Returns false if there is no drive prefix
// ----------------------------------------------------------------
static bool SplitDrive(const FString& Path, FString& rDrive, FPath& rRest)
{
	int iSlash = Path.Find('/');
	const int iBackslash = Path.Find('\\');
	if (iBackslash != F_STRING_INVALID_POSITION && (iSlash == F_STRING_INVALID_POSITION || iBackslash < iSlash))
		iSlash = iBackslash;

	const int iColon = Path.Find(':');

	// A drive is at least two characters to avoid colliding with OS drive letters (C:)
	if (iColon < 2 || (iSlash != F_STRING_INVALID_POSITION && iSlash < iColon))
		return false;

	rDrive = Path.GetSubstring(0, iColon);

	FString Remainder = Path.GetSubstring(iColon + 1);
	if (Remainder.IsNonEmpty() && (Remainder[0] == '/' || Remainder[0] == '\\'))
		Remainder.RemoveAt(0);

	rRest = FPath::ConstructFilename(Remainder);

	return true;
}

// ----------------------------------------------------------------
// Function:	PrepareMountPath
// Description:	Normalizes and validates a path
// ----------------------------------------------------------------
static bool PrepareMountPath(FPath& rPath)
{
	F_ASSERT(rPath.IsRelative());
	rPath.Normalize();
	return rPath.IsEscaping() == false;
}

// ----------------------------------------------------------------
// Class:		FVirtualFileCollector
// Description:	Collects walked files into virtual paths
// ----------------------------------------------------------------
class FVirtualFileCollector final : public FFileSystemWalker
{
public:
	FVirtualFileCollector(FUniqueArray<FPath>& rFiles)
		: m_rFiles(rFiles)
	{
	}

	virtual void OnWalkFile(const FPath& BasePath, const FPath& FilePath) override
	{
		m_rFiles.Insert(BasePath + FilePath);
	}

private:
	FUniqueArray<FPath>& m_rFiles;
};

// ----------------------------------------------------------------
// Class:		FVirtualGlobCollector
// Description:	Collect files that match a base-relative glob
// ----------------------------------------------------------------
class FVirtualGlobCollector final : public FFileSystemWalker
{
public:
	FVirtualGlobCollector(const FGlobPattern& Pattern, FUniqueArray<FPath>& rFiles)
		: m_Pattern(Pattern)
		, m_rFiles(rFiles)
	{
	}

	virtual void OnWalkFile(const FPath& BasePath, const FPath& FilePath) override
	{
		if (m_Pattern.MatchPath(FilePath))
		{
			m_rFiles.Insert(BasePath + FilePath);
		}
	}

private:
	const FGlobPattern& m_Pattern;
	FUniqueArray<FPath>& m_rFiles;
};

// ----------------------------------------------------------------
// Class:		FUniqueVirtualWalkForwarder
// Description:	Forwards unique mount-relative walk callbacks as virtual callbacks
// ----------------------------------------------------------------
class FUniqueVirtualWalkForwarder final : public FFileSystemWalker
{
public:
	FUniqueVirtualWalkForwarder(const FPath& VirtualBasePath, FFileSystemWalker& rWalker)
		: m_VirtualBasePath(VirtualBasePath)
		, m_rWalker(rWalker)
	{
	}

	virtual void OnWalkFile(const FPath&, const FPath& FilePath) override
	{
		if (m_Files.Insert(FilePath))
			m_rWalker.OnWalkFile(m_VirtualBasePath, FilePath);
	}

	virtual void OnEnterDirectory(const FPath&, const FPath& DirectoryPath) override
	{
		const bool bForward = m_Directories.Insert(DirectoryPath);
		m_ForwardLeaveStack.PushBack(bForward);
		if (bForward)
			m_rWalker.OnEnterDirectory(m_VirtualBasePath, DirectoryPath);
	}

	virtual void OnLeaveDirectory(const FPath&, const FPath& DirectoryPath) override
	{
		F_ASSERT(m_ForwardLeaveStack.IsNonEmpty());
		const bool bForward = m_ForwardLeaveStack.PopBack();
		if (bForward)
			m_rWalker.OnLeaveDirectory(m_VirtualBasePath, DirectoryPath);
	}

private:
	const FPath& m_VirtualBasePath;
	FFileSystemWalker& m_rWalker;
	FUniqueArray<FPath> m_Files;
	FUniqueArray<FPath> m_Directories;
	FArray<bool> m_ForwardLeaveStack;
};

// ----------------------------------------------------------------
// Function:	Mount
// Description:	N/A
// ----------------------------------------------------------------
bool FVirtualFileSystem::Mount(const FString& Drive, FUniquePtr<FMount> Mount)
{
	if (!Mount.IsValid())
		return false;

	const FString NormalizedDrive = NormalizeDrive(Drive);
	if (!F_VERIFY_MSG(NormalizedDrive.GetLength() != 1, "Virtual drive names must contain at least two characters"))
		return false;

	if (Mount->IsWritable())
	{
		const FArray<FMountEntry>& Mounts = GetMounts();
		for (const FMountEntry& Entry : Mounts)
		{
			if (Entry.m_Drive == NormalizedDrive && Entry.m_Mount->IsWritable())
			{
				F_ASSERT_MSG(false, "Only one writable mount is allowed per drive");
				return false;
			}
		}
	}

	FMountEntry NewEntry;
	NewEntry.m_Drive = NormalizedDrive;
	NewEntry.m_Mount = FMove(Mount);

	GetMounts().PushBack(FMove(NewEntry));

	return true;
}

// ----------------------------------------------------------------
// Function:	Mount
// Description:	N/A
// ----------------------------------------------------------------
bool FVirtualFileSystem::Mount(const FString& Drive, const FPath& Directory, bool bWritable)
{
	return Mount(Drive, FUniquePtr<FMount>(new FDirectoryMount(Directory, bWritable)));
}

// ----------------------------------------------------------------
// Function:	Mount
// Description:	N/A
// ----------------------------------------------------------------
bool FVirtualFileSystem::Mount(const FString& Drive, const FArray<FPath>& Directories, bool bLastWritable)
{
	for (int i = 0; i < Directories.GetNum(); i++)
	{
		const FPath& Directory = Directories[i];
		const bool bLastDirectory = i == Directories.GetNum() - 1;

		if (!Mount(Drive, Directory, bLastWritable && bLastDirectory))
			return false;
	}

	return true;
}

// ----------------------------------------------------------------
// Function:	MountCWD
// Description:	N/A
// ----------------------------------------------------------------
bool FVirtualFileSystem::MountCWD(bool bWritable)
{
	return Mount("", FPath::ConstructDirectory("."), bWritable);
}

// ----------------------------------------------------------------
// Function:	MountArchive
// Description:	N/A
// ----------------------------------------------------------------
bool FVirtualFileSystem::MountArchive(const FString& Drive, const FString& ArchiveFilename)
{
	FUniquePtr<FArchiveMount> Archive(new FArchiveMount);
	if (!Archive->Open(ArchiveFilename))
		return false;

	return Mount(Drive, FUniquePtr<FMount>(Archive.Release()));
}

// ----------------------------------------------------------------
// Function:	MountSave
// Description:	N/A
// ----------------------------------------------------------------
bool FVirtualFileSystem::MountSave(const FString& Organization, const FString& AppName)
{
	F_ASSERT(AppName.IsNonEmpty());

	const FPath SaveDirectory = FPlatform::GetUserPreferenceDirectory(Organization, AppName);
	if (!FFileSystem::DirectoryExists(SaveDirectory) && !SaveDirectory.CreateDirectoriesOnDisk())
		return false;

	return Mount("save", SaveDirectory, true);
}

// ----------------------------------------------------------------
// Function:	MountRAM
// Description:	N/A
// ----------------------------------------------------------------
bool FVirtualFileSystem::MountRAM(const FString& Drive)
{
	return Mount(Drive, FUniquePtr<FMount>(new FMemoryMount));
}

// ----------------------------------------------------------------
// Function:	MountRAM
// Description:	N/A
// ----------------------------------------------------------------
bool FVirtualFileSystem::MountRAM()
{
	return MountRAM("ram");
}

// ----------------------------------------------------------------
// Function:	Unmount
// Description:	N/A
// ----------------------------------------------------------------
bool FVirtualFileSystem::Unmount(const FString& Drive)
{
	const FString DriveName = NormalizeDrive(Drive);

	FArray<FMountEntry>& rMounts = GetMounts();
	bool bRemoved = false;

	for (int i = rMounts.GetNum() - 1; i >= 0; i--)
	{
		if (rMounts[i].m_Drive == DriveName)
		{
			rMounts.RemoveAt(i);
			bRemoved = true;
		}
	}

	return bRemoved;
}

// ----------------------------------------------------------------
// Function:	UnmountAll
// Description:	N/A
// ----------------------------------------------------------------
int FVirtualFileSystem::UnmountAll()
{  
	const int nMounts = GetMounts().GetNum();
	GetMounts().Clear();
	return nMounts;
}

// ----------------------------------------------------------------
// Function:	EnumerateMounts
// Description:	N/A
// ----------------------------------------------------------------
void FVirtualFileSystem::EnumerateMounts(FArray<LMountInfo>& rMountInfos)
{
	rMountInfos.Clear();

	const FArray<FMountEntry>& Mounts = GetMounts();
	rMountInfos.Reserve(Mounts.GetNum());
	for (const FMountEntry& Entry : Mounts)
	{
		LMountInfo Info;
		Info.m_Drive = Entry.m_Drive;
		Info.m_Description = Entry.m_Mount->GetDescription();
		Info.m_bWritable = Entry.m_Mount->IsWritable();
		rMountInfos.PushBack(FMove(Info));
	}
}

// ----------------------------------------------------------------
// Function:	OpenRead
// Description:	N/A
// ----------------------------------------------------------------
FUniquePtr<FReader> FVirtualFileSystem::OpenRead(const FString& VirtualPath)
{
	const FPath FilePath = FPath::ConstructFilename(VirtualPath);

	// Real OS path: open directly from disk
	if (FilePath.IsAbsolute())
	{
		FUniquePtr<FReader> Reader(new FBlockFileReader(FilePath));
		if (Reader->IsReady())
			return Reader;

		return nullptr;
	}

	FString Drive;
	FPath Rest;

	const bool bHasDrive = SplitDrive(VirtualPath, Drive, Rest);
	if (!bHasDrive)
		Rest = FilePath;
	if (!PrepareMountPath(Rest))
		return nullptr;

	// Walk mounts newest-first so the last-mounted source wins
	FArray<FMountEntry>& rMounts = GetMounts();
	for (int i = rMounts.GetNum(); i--;)
	{
		FMountEntry& rEntry = rMounts[i];
		if (rEntry.m_Drive == Drive)
		{
			FUniquePtr<FReader> Reader = rEntry.m_Mount->OpenRead(Rest);
			if (Reader.IsValid())
				return FUniquePtr<FReader>(new FVirtualReader(FMove(Reader), VirtualPath));
		}
	}

	// Disk fallback for drive-less paths only
	if (!bHasDrive)
	{
		FUniquePtr<FReader> Reader(new FBlockFileReader(FilePath));
		if (Reader->IsReady())
			return Reader;
	}

	return nullptr;
}

// ----------------------------------------------------------------
// Function:	OpenWrite
// Description:	N/A
// ----------------------------------------------------------------
FUniquePtr<FWriter> FVirtualFileSystem::OpenWrite(const FString& VirtualPath)
{
	const FPath FilePath = FPath::ConstructFilename(VirtualPath);

	// Real OS path: write directly to disk
	if (FilePath.IsAbsolute())
	{
		if (!FilePath.CreateDirectoriesOnDisk())
			return nullptr;

		FUniquePtr<FWriter> Writer(new FBlockFileWriter(FilePath));
		if (Writer->IsReady())
			return Writer;

		return nullptr;
	}

	FString Drive;
	FPath Rest;
	const bool bHasDrive = SplitDrive(VirtualPath, Drive, Rest);
	if (!bHasDrive)
		Rest = FilePath;
	if (!PrepareMountPath(Rest))
		return nullptr;

	FArray<FMountEntry>& rMounts = GetMounts();
	for (int i = rMounts.GetNum() - 1; i >= 0; i--)
	{
		FMountEntry& rEntry = rMounts[i];
		if (rEntry.m_Drive != Drive || !rEntry.m_Mount->IsWritable())
			continue;

		FUniquePtr<FWriter> Writer = rEntry.m_Mount->OpenWrite(Rest);
		if (Writer.IsValid())
			return Writer;
	}

	// Disk fallback for drive-less paths only
	if (!bHasDrive)
	{
		if (!FilePath.CreateDirectoriesOnDisk())
			return nullptr;

		FUniquePtr<FWriter> Writer(new FBlockFileWriter(FilePath));
		if (Writer->IsReady())
			return Writer;
	}

	return nullptr;
}

// ----------------------------------------------------------------
// Function:	FileExists
// Description:	N/A
// ----------------------------------------------------------------
bool FVirtualFileSystem::FileExists(const FString& VirtualPath)
{
	FFileInfo Info;
	return GetFileInfo(VirtualPath, Info) && Info.IsFile();
}

// ----------------------------------------------------------------
// Function:	DirectoryExists
// Description:	N/A
// ----------------------------------------------------------------
bool FVirtualFileSystem::DirectoryExists(const FString& VirtualPath)
{
	FFileInfo Info;
	return GetFileInfo(VirtualPath, Info) && Info.IsDirectory();
}

// ----------------------------------------------------------------
// Function:	DeleteFile
// Description:	N/A
// ----------------------------------------------------------------
bool FVirtualFileSystem::DeleteFile(const FString& VirtualPath)
{
	const FPath FilePath = FPath::ConstructFilename(VirtualPath);

	if (FilePath.IsAbsolute())
	{
		FFileInfo Info;
		return FFileSystem::GetFileInfo(FilePath, Info) && Info.IsFile() && FFileSystem::DeleteFile(FilePath);
	}

	FString Drive;
	FPath Rest;
	const bool bHasDrive = SplitDrive(VirtualPath, Drive, Rest);
	if (!bHasDrive)
		Rest = FilePath;
	if (!PrepareMountPath(Rest))
		return false;

	FArray<FMountEntry>& rMounts = GetMounts();
	for (int i = rMounts.GetNum() - 1; i >= 0; i--)
	{
		FMountEntry& rEntry = rMounts[i];
		if (rEntry.m_Drive == Drive && rEntry.m_Mount->IsWritable())
			return rEntry.m_Mount->DeleteFile(Rest);
	}

	if (!bHasDrive)
	{
		FFileInfo Info;
		return FFileSystem::GetFileInfo(FilePath, Info) && Info.IsFile() && FFileSystem::DeleteFile(FilePath);
	}

	return false;
}

// ----------------------------------------------------------------
// Function:	Walk
// Description:	N/A
// ----------------------------------------------------------------
bool FVirtualFileSystem::Walk(const FPath& BasePath, const FString& Pattern, bool bRecursive, FFileSystemWalker& rWalker)
{
	F_ASSERT(BasePath.IsDirectoryPath());

	if (BasePath.IsAbsolute())
		return FFileSystem::Walk(BasePath, Pattern, bRecursive, rWalker);

	FString Drive;
	FPath Rest;
	const bool bHasDrive = SplitDrive(BasePath, Drive, Rest);
	if (!bHasDrive)
		Rest = BasePath;
	if (!Rest.IsDirectoryPath())
		Rest = FPath::ConstructDirectory(Rest);
	if (!PrepareMountPath(Rest))
		return false;

	bool bWalkedMount = false;
	FUniqueVirtualWalkForwarder Walker(BasePath, rWalker);

	FArray<FMountEntry>& rMounts = GetMounts();
	for (int i = 0; i < rMounts.GetNum(); i++)
	{
		const FMountEntry& rEntry = rMounts[i];
		if (rEntry.m_Drive != Drive)
			continue;

		if (rEntry.m_Mount->Walk(Rest, Pattern, bRecursive, Walker))
			bWalkedMount = true;
	}

	if (!bHasDrive && FFileSystem::DirectoryExists(BasePath))
		return FFileSystem::Walk(BasePath, Pattern, bRecursive, Walker) || bWalkedMount;

	return bWalkedMount;
}

// ----------------------------------------------------------------
// Function:	GetFileInfo
// Description:	N/A
// ----------------------------------------------------------------
bool FVirtualFileSystem::GetFileInfo(const FString& VirtualPath, FFileInfo& rInfo)
{
	const FPath Path = FPath::ConstructAuto(VirtualPath);

	if (Path.IsAbsolute())
		return FFileSystem::GetFileInfo(Path, rInfo);

	FString Drive;
	FPath Rest;
	const bool bHasDrive = SplitDrive(VirtualPath, Drive, Rest);
	if (!bHasDrive)
		Rest = Path;
	else if (Path.IsDirectoryPath() && !Rest.IsDirectoryPath())
		Rest = FPath::ConstructDirectory(Rest);
	if (!PrepareMountPath(Rest))
		return false;

	FArray<FMountEntry>& rMounts = GetMounts();
	for (int i = rMounts.GetNum(); i--;)
	{
		FMountEntry& rEntry = rMounts[i];
		if (rEntry.m_Drive == Drive && rEntry.m_Mount->GetFileInfo(Rest, rInfo))
			return true;
	}

	if (!bHasDrive)
		return FFileSystem::GetFileInfo(Path, rInfo);

	return false;
}

// ----------------------------------------------------------------
// Function:	CollectFiles
// Description:	N/A
// ----------------------------------------------------------------
FUniqueArray<FPath> FVirtualFileSystem::CollectFiles(const FString& Pattern)
{
	FUniqueArray<FPath> Files;

	const FPath PatternPath = FPath::ConstructAuto(Pattern);
	if (PatternPath.IsAbsolute())
	{
		return FFileSystem::CollectFiles(Pattern);
	}

	FPath BasePath = PatternPath.GetDirectories();
	const FPath PatternFilename = PatternPath.GetFilename();
	FVirtualFileCollector Collector(Files);
	FVirtualFileSystem::Walk(BasePath, PatternFilename, true, Collector);
	return Files;
}

// ----------------------------------------------------------------
// Function:	CollectGlob
// Description:	Collect files matching a path glob
// ----------------------------------------------------------------
FUniqueArray<FPath> FVirtualFileSystem::CollectGlob(const FString& Pattern)
{
	const FPath PatternPath = FPath::ConstructAuto(Pattern);
	if (PatternPath.IsAbsolute())
	{
		return FFileSystem::CollectGlob(Pattern);
	}

	FUniqueArray<FPath> Files;
	FPath BasePath;
	FString RelativePattern;

	if (!FGlobPattern::SplitBase(Pattern, BasePath, RelativePattern))
	{
		return Files;
	}

	FGlobPattern GlobPattern;
	GlobPattern.Compile(RelativePattern);

	FVirtualGlobCollector Collector(GlobPattern, Files);
	FVirtualFileSystem::Walk(BasePath, "*", GlobPattern.RequiresRecursiveWalk(), Collector);
	return Files;
}
