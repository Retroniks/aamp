// ----------------------------------------------------------------
// File: layeredfilesystem.cpp
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#include "layeredfilesystem.h"
#include "filestream.h"

FLayeredFileSystem g_LayeredFileSystem;

// ----------------------------------------------------------------
// Function:	FLayeredFileSystem
// Description:	N/A
// ----------------------------------------------------------------
FLayeredFileSystem::FLayeredFileSystem()
{
	AddPath(FPath::ConstructDirectory("."));
}

// ----------------------------------------------------------------
// Function:	AddPath
// Description:	N/A
// ----------------------------------------------------------------
bool FLayeredFileSystem::AddPath(const FPath& Path)
{
	F_ASSERT(Path.IsDirectoryPath());

	LSearchEntry SearchEntry;
	SearchEntry.m_Path = Path;
	m_SearchEntries.PushBack(SearchEntry);

	return true;
}

// ----------------------------------------------------------------
// Function:	AddArchive
// Description:	N/A
// ----------------------------------------------------------------
bool FLayeredFileSystem::AddArchive(const FString& Filename)
{
	FUniquePtr<FArchiveReader> Archive(new FArchiveReader);
	if (Archive->Open(Filename))
	{
		LSearchEntry SearchEntry;
		SearchEntry.m_Archive = Archive;
		m_SearchEntries.PushBack(SearchEntry);

		return true;
	}

	return false;
}

// ----------------------------------------------------------------
// Function:	Open
// Description:	N/A
// ----------------------------------------------------------------
FUniquePtr<FReader> FLayeredFileSystem::Open(const FString& Filename)
{
	const FPath FilePath = FPath::ConstructFilename(Filename);
	FUniquePtr<FReader> Reader;

	if (FilePath.IsAbsolute())
	{
		// Absolute path
		Reader.Reset(new FBlockFileReader(FilePath));
		if (Reader->IsReady())
			return Reader;

		return nullptr;
	}

	for (auto& rEntry : m_SearchEntries)
	{
		if (rEntry.m_Archive)
		{
			// Archive
			Reader = rEntry.m_Archive->GetFile(Filename);
		}
		else
		{
			// Search path
			Reader.Reset(new FBlockFileReader(rEntry.m_Path + FilePath));
			if (!Reader->IsReady())
				Reader.Reset();
		}

		if (Reader != nullptr && Reader->IsReady())
			return Reader;
	}

	// Fallback to disk
	Reader.Reset(new FBlockFileReader(FilePath));
	if (Reader->IsReady())
		return Reader;

	return nullptr;
}

// ----------------------------------------------------------------
// Function:	Collect
// Description:	N/A
// ----------------------------------------------------------------
FUniqueArray<FString> FLayeredFileSystem::Collect(const FString& Pattern)
{
	FUniqueArray<FString> Files;
	FFileCollector FileCollector;

	const FPath PatternPath = FPath::ConstructAuto(Pattern);
	if (PatternPath.IsAbsolute())
	{
		// Absolute path
		FPath AbsoluteDirectory = PatternPath;
		AbsoluteDirectory.StripFilename();
		FileCollector.Collect(AbsoluteDirectory, PatternPath.GetFilename(), true, true);

		const int nFiles = FileCollector.GetNum();
		for (int i = 0; i < nFiles; i++)
			Files.Insert(FileCollector.GetFile(i));

		return Files;
	}

	for (auto& rEntry : m_SearchEntries)
	{
		if (rEntry.m_Archive)
		{
			// Archive
			const int nFiles = rEntry.m_Archive->GetNumFiles();
			for (int i = 0; i < nFiles; i++)
			{
				const FPath Filename = rEntry.m_Archive->GetFilename(i);
				if (FStringTools::MatchWildcards(Filename.GetPtr(), Pattern.GetPtr()))
					Files.Insert(Filename);
			}
		}
		else
		{
			// Search path
			FileCollector.Clear();
			FileCollector.Collect(rEntry.m_Path, Pattern, true, false);

			const int nFiles = FileCollector.GetNum();
			for (int i = 0; i < nFiles; i++)
				Files.Insert(FileCollector.GetFile(i));
		}
	}

	return Files;
}
