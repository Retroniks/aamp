// ----------------------------------------------------------------
// File: archiveutil.cpp
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#include <framework/base/platform/filesystem.h>
#include <framework/base/platform/globcollector.h>
#include <framework/base/text/globpattern.h>
#include "archive.h"
#include "archiveutil.h"

// ----------------------------------------------------------------
// Function:	CollectArchiveGlob
// Description:	Collect the files in a zip archive that match the glob
// ----------------------------------------------------------------
static void CollectArchiveGlob(const FPath& ArchivePath, const FPath& BasePath, const FString& Prefix, const FGlobPattern& Pattern, FUniqueArray<FPath>& rFiles)
{
	FArchiveReader ArchiveReader;
	if (!ArchiveReader.Open(ArchivePath))
		return;

	const int nFiles = ArchiveReader.GetNumFiles();
	for (int i = 0; i < nFiles; i++)
	{
		if (ArchiveReader.IsDirectory(i))
			continue;

		const FPath RelativePath = FPath::ConstructFilename(Prefix + ArchiveReader.GetFilename(i).GetPosixString());
		if (Pattern.MatchPath(RelativePath))
			rFiles.Insert(BasePath + RelativePath);
	}
}

// ----------------------------------------------------------------
// Class:		FArchiveGlobCollector
// Description:	Collect the walked files that match a glob and search zip archives when recursive
// ----------------------------------------------------------------
class FArchiveGlobCollector final : public FGlobCollector
{
public:
	FArchiveGlobCollector(const FGlobPattern& Pattern, FUniqueArray<FPath>& rFiles) : FGlobCollector(Pattern, rFiles) { }

	virtual void OnWalkFile(const FPath& BasePath, const FPath& FilePath) override
	{
		const FGlobPattern& Pattern = GetPattern();
		if (Pattern.RequiresRecursiveWalk() && FilePath.GetFileExtension().CompareCaseInsensitive("zip") == 0 && !Pattern.MatchPath(FilePath))
			CollectArchiveGlob(BasePath + FilePath, BasePath, FilePath.GetPosixString() + "/", Pattern, GetFiles());
		else
			FGlobCollector::OnWalkFile(BasePath, FilePath);
	}
};

// ----------------------------------------------------------------
// Function:	CollectGlob
// Description:	N/A
// ----------------------------------------------------------------
FUniqueArray<FPath> FArchiveUtil::CollectGlob(const FString& Pattern, bool bCaseSensitive)
{
	FUniqueArray<FPath> Files;
	FPath BasePath;
	FString RelativePattern;
	if (!FGlobPattern::SplitBase(Pattern, BasePath, RelativePattern))
		return Files;

	// A base inside a zip archive moves to the archive root
	const FString Base = BasePath.GetPosixString();
	const int iArchiveEnd = Base.FindCaseInsensitive(".zip/");
	if (iArchiveEnd != F_STRING_INVALID_POSITION)
	{
		RelativePattern = Base.GetSubstring(iArchiveEnd + 5) + RelativePattern;
		BasePath = FPath::ConstructDirectory(Base.GetSubstring(0, iArchiveEnd + 5));
	}

	FGlobPattern GlobPattern;
	if (bCaseSensitive)
		GlobPattern.Compile(RelativePattern);
	else
		GlobPattern.CompileCaseInsensitive(RelativePattern);

	if (iArchiveEnd != F_STRING_INVALID_POSITION)
	{
		CollectArchiveGlob(FPath::ConstructFilename(Base.GetSubstring(0, iArchiveEnd + 4)), BasePath, "", GlobPattern, Files);
	}
	else
	{
		FArchiveGlobCollector Collector(GlobPattern, Files);
		FFileSystem::Walk(BasePath, "*", GlobPattern.RequiresRecursiveWalk(), Collector);
	}

	return Files;
}
