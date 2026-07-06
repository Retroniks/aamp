// ----------------------------------------------------------------
// File: mount.cpp
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#include <framework/base/platform/fileinfo.h>
#include <framework/base/platform/filesystem.h>
#include <framework/base/container/stringtools.h>
#include "filestream.h"
#include "mount.h"

// ----------------------------------------------------------------
// Function:	FDirectoryMount
// Description:	N/A
// ----------------------------------------------------------------
FDirectoryMount::FDirectoryMount(const FPath& Directory, bool bWritable)
	: m_Directory(Directory)
	, m_bWritable(bWritable)
{
	F_ASSERT(Directory.IsDirectoryPath());
}

// ----------------------------------------------------------------
// Function:	OpenRead
// Description:	N/A
// ----------------------------------------------------------------
FUniquePtr<FReader> FDirectoryMount::OpenRead(const FPath& RelativePath)
{
	F_ASSERT(RelativePath.IsRelative());

	FUniquePtr<FReader> Reader(new FBlockFileReader(m_Directory + RelativePath));
	if (Reader->IsReady())
		return Reader;

	return nullptr;
}

// ----------------------------------------------------------------
// Function:	GetFileInfo
// Description:	N/A
// ----------------------------------------------------------------
bool FDirectoryMount::GetFileInfo(const FPath& RelativePath, FFileInfo& rInfo) const
{
	F_ASSERT(RelativePath.IsRelative());

	return FFileSystem::GetFileInfo(m_Directory + RelativePath, rInfo);
}

// ----------------------------------------------------------------
// Function:	Walk
// Description:	N/A
// ----------------------------------------------------------------
bool FDirectoryMount::Walk(const FPath& BasePath, const FString& Pattern, bool bRecursive, FFileSystemWalker& rWalker) const
{
	F_ASSERT(BasePath.IsRelative());
	F_ASSERT(BasePath.IsDirectoryPath());

	class LWalker final : public FFileSystemWalker
	{
	public:
		LWalker(const FPath& BasePath, FFileSystemWalker& rWalker)
			: m_BasePath(BasePath)
			, m_rWalker(rWalker)
		{
		}

		virtual void OnWalkFile(const FPath&, const FPath& FilePath) override
		{
			m_rWalker.OnWalkFile(m_BasePath, FilePath);
		}

		virtual void OnEnterDirectory(const FPath&, const FPath& DirectoryPath) override
		{
			m_rWalker.OnEnterDirectory(m_BasePath, DirectoryPath);
		}

		virtual void OnLeaveDirectory(const FPath&, const FPath& DirectoryPath) override
		{
			m_rWalker.OnLeaveDirectory(m_BasePath, DirectoryPath);
		}

	private:
		const FPath& m_BasePath;
		FFileSystemWalker& m_rWalker;
	};

	LWalker Walker(BasePath, rWalker);
	return FFileSystem::Walk(m_Directory + BasePath, Pattern, bRecursive, Walker);
}

// ----------------------------------------------------------------
// Function:	CollectFiles
// Description:	N/A
// ----------------------------------------------------------------
void FDirectoryMount::CollectFiles(const FString& Pattern, FUniqueArray<FString>& rResults) const
{
	FFileCollector Collector;
	Collector.CollectFiles(m_Directory, Pattern, true, false);

	const int nFiles = Collector.GetNumFiles();
	for (int i = 0; i < nFiles; i++)
		rResults.Insert(Collector.GetFile(i));
}

// ----------------------------------------------------------------
// Function:	OpenWrite
// Description:	N/A
// ----------------------------------------------------------------
FUniquePtr<FWriter> FDirectoryMount::OpenWrite(const FPath& RelativePath)
{
	F_ASSERT(RelativePath.IsRelative());

	if (!m_bWritable)
		return nullptr;

	const FPath FullPath = m_Directory + RelativePath;
	if (!FullPath.CreateDirectoriesOnDisk())
		return nullptr;

	FUniquePtr<FWriter> Writer(new FBlockFileWriter(FullPath));
	if (Writer->IsReady())
		return Writer;

	return nullptr;
}

// ----------------------------------------------------------------
// Function:	DeleteFile
// Description:	N/A
// ----------------------------------------------------------------
bool FDirectoryMount::DeleteFile(const FPath& RelativePath)
{
	F_ASSERT(RelativePath.IsRelative());

	if (!m_bWritable)
		return false;

	const FPath FullPath = m_Directory + RelativePath;
	FFileInfo Info;
	return FFileSystem::GetFileInfo(FullPath, Info) && Info.IsFile() && FFileSystem::DeleteFile(FullPath);
}

//////////////////////////////////////////////////////////////////////////

// ----------------------------------------------------------------
// Function:	Open
// Description:	N/A
// ----------------------------------------------------------------
bool FArchiveMount::Open(const FString& Filename)
{
	return m_Archive.Open(Filename);
}

// ----------------------------------------------------------------
// Function:	OpenRead
// Description:	N/A
// ----------------------------------------------------------------
FUniquePtr<FReader> FArchiveMount::OpenRead(const FPath& RelativePath)
{
	F_ASSERT(RelativePath.IsRelative());

	return m_Archive.GetFile(RelativePath.GetPosixString());
}

// ----------------------------------------------------------------
// Function:	GetFileInfo
// Description:	N/A
// ----------------------------------------------------------------
bool FArchiveMount::GetFileInfo(const FPath& RelativePath, FFileInfo& rInfo) const
{
	F_ASSERT(RelativePath.IsRelative());

	if (RelativePath.IsDirectoryPath())
	{
		if (RelativePath.IsEmpty())
		{
			if (m_Archive.GetNumFiles() == 0)
				return false;
		}
		else
		{
			const FString& Directory = RelativePath.GetPosixString();
			bool bFound = false;
			const int nFiles = m_Archive.GetNumFiles();
			for (int i = 0; i < nFiles; i++)
			{
				const FPath Filename = m_Archive.GetFilename(i);
				if (Filename.GetPosixString().BeginsWith(Directory, true))
				{
					bFound = true;
					break;
				}
			}

			if (!bFound)
				return false;
		}

		rInfo = FFileInfo();
		rInfo.m_Type = FFileInfo::DIRECTORY;
		return true;
	}

	if (!m_Archive.GetFileInfo(RelativePath.GetPosixString(), rInfo))
		return false;

	rInfo.m_Type = FFileInfo::FILE;

	return true;
}

// ----------------------------------------------------------------
// Function:	Walk
// Description:	N/A
// ----------------------------------------------------------------
bool FArchiveMount::Walk(const FPath& BasePath, const FString& Pattern, bool bRecursive, FFileSystemWalker& rWalker) const
{
	F_ASSERT(BasePath.IsRelative());
	F_ASSERT(BasePath.IsDirectoryPath());

	FPath PatternPath = FPath::ConstructAuto(Pattern);
	const FPath PatternFilename = PatternPath.GetFilename();
	PatternPath.StripFilename();

	const FPath SearchDirectory = BasePath + PatternPath;
	const FString& SearchDirectoryString = SearchDirectory.GetPosixString();

	FUniqueArray<FPath> Directories;
	const int nFiles = m_Archive.GetNumFiles();
	for (int i = 0; i < nFiles; i++)
	{
		const FPath Filename = m_Archive.GetFilename(i);
		const FString& FilenameString = Filename.GetPosixString();
		if (!FilenameString.BeginsWith(SearchDirectoryString, true))
			continue;

		const FString Remainder = FilenameString.GetSubstring(SearchDirectoryString.GetLength());
		if (Remainder.IsEmpty())
			continue;

		const int iSlash = Remainder.Find('/');
		if (iSlash != F_STRING_INVALID_POSITION)
		{
			int iDirectorySlash = iSlash;
			while (iDirectorySlash != F_STRING_INVALID_POSITION)
			{
				const FPath Directory = PatternPath + FPath::ConstructDirectory(Remainder.GetSubstring(0, iDirectorySlash + 1));
				if (Directories.Insert(Directory))
				{
					rWalker.OnEnterDirectory(BasePath, Directory);
					rWalker.OnLeaveDirectory(BasePath, Directory);
				}

				if (!bRecursive)
					break;

				iDirectorySlash = Remainder.Find('/', iDirectorySlash + 1);
			}

			if (!bRecursive)
				continue;
		}

		if (iSlash == F_STRING_INVALID_POSITION || bRecursive)
		{
			const FPath RelativeFile = PatternPath + FPath::ConstructFilename(Remainder);
			if (FStringTools::MatchWildcards(RelativeFile.GetFilename().GetPtr(), PatternFilename.GetPtr()))
				rWalker.OnWalkFile(BasePath, RelativeFile);
		}
	}

	return true;
}

// ----------------------------------------------------------------
// Function:	CollectFiles
// Description:	N/A
// ----------------------------------------------------------------
void FArchiveMount::CollectFiles(const FString& Pattern, FUniqueArray<FString>& rResults) const
{
	const int nFiles = m_Archive.GetNumFiles();
	for (int i = 0; i < nFiles; i++)
	{
		const FPath Filename = m_Archive.GetFilename(i);
		if (FStringTools::MatchWildcards(Filename.GetPtr(), Pattern.GetPtr()))
			rResults.Insert(Filename);
	}
}
