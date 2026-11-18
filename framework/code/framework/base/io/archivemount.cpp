// ----------------------------------------------------------------
// File: archivemount.cpp
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#include <framework/base/platform/fileinfo.h>
#include <framework/base/platform/filesystem.h>
#include <framework/base/container/stringtools.h>
#include <framework/base/container/uniquearray.h>
#include "archivemount.h"

// ----------------------------------------------------------------
// Function:	Open
// Description:	N/A
// ----------------------------------------------------------------
bool FArchiveMount::Open(const FString& Filename)
{
	if (!m_Archive.Open(Filename))
		return false;

	m_Filename = Filename;
	return true;
}

// ----------------------------------------------------------------
// Function:	OpenRead
// Description:	N/A
// ----------------------------------------------------------------
FUniquePtr<FReader> FArchiveMount::OpenRead(const FPath& RelativePath)
{
	F_ASSERT(RelativePath.IsRelative());

	FFileInfo Info;
	if (m_Archive.GetFileInfo(RelativePath.GetPosixString(), Info))
		return m_Archive.GetFile(RelativePath.GetPosixString());

	return nullptr;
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
// Function:	GetDescription
// Description:	N/A
// ----------------------------------------------------------------
FString FArchiveMount::GetDescription() const
{
	return FStringFormat("archive %s", m_Filename.GetPtr());
}
