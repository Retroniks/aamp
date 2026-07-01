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
// Function:	FileExists
// Description:	N/A
// ----------------------------------------------------------------
bool FDirectoryMount::FileExists(const FPath& RelativePath) const
{
	F_ASSERT(RelativePath.IsRelative());

	return FFileSystem::FileExists(m_Directory + RelativePath);
}

// ----------------------------------------------------------------
// Function:	GetFileInfo
// Description:	N/A
// ----------------------------------------------------------------
bool FDirectoryMount::GetFileInfo(const FPath& RelativePath, FFileInfo& rInfo) const
{
	F_ASSERT(RelativePath.IsRelative());

	const FPath FullPath = m_Directory + RelativePath;
	return FFileSystem::GetFileInfo(FullPath, rInfo);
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
	return FFileSystem::GetFileInfo(FullPath, Info) && FFileSystem::DeleteFile(FullPath);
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
// Function:	FileExists
// Description:	N/A
// ----------------------------------------------------------------
bool FArchiveMount::FileExists(const FPath& RelativePath) const
{
	F_ASSERT(RelativePath.IsRelative());

	const int nFiles = m_Archive.GetNumFiles();
	for (int i = 0; i < nFiles; i++)
	{
		if (m_Archive.GetFilename(i) == RelativePath)
			return true;
	}

	return false;
}

// ----------------------------------------------------------------
// Function:	GetFileInfo
// Description:	N/A
// ----------------------------------------------------------------
bool FArchiveMount::GetFileInfo(const FPath& RelativePath, FFileInfo& rInfo) const
{
	F_ASSERT(RelativePath.IsRelative());

	return m_Archive.GetFileInfo(RelativePath.GetPosixString(), rInfo);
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
