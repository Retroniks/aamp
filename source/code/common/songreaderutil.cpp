// ----------------------------------------------------------------
// File: songreaderutil.cpp
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#include <framework/base/io/archivemount.h>
#include <framework/base/io/filestream.h>
#include <framework/base/platform/filesystem.h>
#include <framework/base/text/globpattern.h>
#include "songreaderutil.h"

// ----------------------------------------------------------------
// Class:		LArchiveWalker
// Description:	Puts a base path in front of the base paths and a prefix in front of the file paths an archive mount walks
// ----------------------------------------------------------------
class LArchiveWalker final : public FFileSystemWalker
{
public:
	LArchiveWalker(const FPath& BasePath, const FPath& Prefix, FFileSystemWalker& rWalker) : m_BasePath(BasePath), m_Prefix(Prefix), m_rWalker(rWalker) { }

	void OnWalkFile(const FPath& BasePath, const FPath& FilePath) override { m_rWalker.OnWalkFile(m_BasePath + BasePath, m_Prefix + FilePath); }
	void OnEnterDirectory(const FPath& BasePath, const FPath& DirectoryPath) override { m_rWalker.OnEnterDirectory(m_BasePath + BasePath, m_Prefix + DirectoryPath); }
	void OnLeaveDirectory(const FPath& BasePath, const FPath& DirectoryPath) override { m_rWalker.OnLeaveDirectory(m_BasePath + BasePath, m_Prefix + DirectoryPath); }

private:
	const FPath m_BasePath;
	const FPath m_Prefix;
	FFileSystemWalker& m_rWalker;
};

// ----------------------------------------------------------------
// Function:	WalkArchive
// Description:	Walk a directory in a zip archive
// ----------------------------------------------------------------
static bool WalkArchive(const FPath& ArchivePath, const FPath& DirectoryPath, bool bRecursive, FFileSystemWalker& rWalker)
{
	FArchiveMount ArchiveMount;
	if (!ArchiveMount.Open(ArchivePath))
		return false;

	return ArchiveMount.Walk(DirectoryPath, "*", bRecursive, rWalker);
}

// ----------------------------------------------------------------
// Class:		LGlobWalker
// Description:	Passes on the files that match a glob and walks the zip archives that don't match when the glob is recursive
// ----------------------------------------------------------------
class LGlobWalker final : public FFileSystemWalker
{
public:
	LGlobWalker(const FGlobPattern& Pattern, FFileSystemWalker& rWalker) : m_Pattern(Pattern), m_rWalker(rWalker) { }

	void OnWalkFile(const FPath& BasePath, const FPath& FilePath) override
	{
		if (m_Pattern.MatchPath(FilePath))
		{
			m_rWalker.OnWalkFile(BasePath, FilePath);
		}
		else if (m_Pattern.RequiresRecursiveWalk() && FilePath.GetFileExtension().CompareCaseInsensitive("zip") == 0)
		{
			LArchiveWalker ArchiveWalker(BasePath, FPath::ConstructDirectory(FilePath.GetPosixString()), *this);
			WalkArchive(BasePath + FilePath, FPath::ConstructDirectory(""), true, ArchiveWalker);
		}
	}

private:
	const FGlobPattern& m_Pattern;
	FFileSystemWalker& m_rWalker;
};

// ----------------------------------------------------------------
// Function:	Open
// Description:	Open a song from disk and fall back to a zip archive
// ----------------------------------------------------------------
FUniquePtr<FReader> ASongReaderUtil::Open(const FPath& SongPath)
{
	FUniquePtr<FReader> Reader(new FBlockFileReader(SongPath));

	if (!Reader->IsReady())
		Reader = m_ArchiveReader.OpenFile(SongPath.GetPosixString());

	return Reader;
}

// ----------------------------------------------------------------
// Function:	WalkGlob
// Description:	Walk the files that match a glob on disk or in a zip archive
// ----------------------------------------------------------------
bool ASongReaderUtil::WalkGlob(const FString& Pattern, FFileSystemWalker& rWalker)
{
	FPath BasePath;
	FString RelativePattern;
	if (!FGlobPattern::SplitBase(Pattern, BasePath, RelativePattern))
		return false;

	// A base inside a zip archive moves to the archive root so the directories in the archive match without case too
	const FString Base = BasePath.GetPosixString();
	const int iArchiveEnd = Base.FindCaseInsensitive(".zip/");
	if (iArchiveEnd != F_STRING_INVALID_POSITION)
	{
		RelativePattern = Base.GetSubstring(iArchiveEnd + 5) + RelativePattern;
		BasePath = FPath::ConstructDirectory(Base.GetSubstring(0, iArchiveEnd + 5));
	}

	FGlobPattern GlobPattern;
	GlobPattern.CompileCaseInsensitive(RelativePattern);

	LGlobWalker GlobWalker(GlobPattern, rWalker);
	if (iArchiveEnd == F_STRING_INVALID_POSITION)
		return FFileSystem::Walk(BasePath, "*", GlobPattern.RequiresRecursiveWalk(), GlobWalker);

	LArchiveWalker ArchiveWalker(BasePath, FPath::ConstructDirectory(""), GlobWalker);

	return WalkArchive(FPath::ConstructFilename(Base.GetSubstring(0, iArchiveEnd + 4)), FPath::ConstructDirectory(""), GlobPattern.RequiresRecursiveWalk(), ArchiveWalker);
}
