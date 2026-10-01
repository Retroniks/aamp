// ----------------------------------------------------------------
// File: playlist.cpp
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#include <framework/base/hash/hash.h>
#include <framework/base/random/random.h>
#include <framework/base/io/archive.h>
#include <framework/base/io/stream.h>
#include <framework/base/io/streamutil.h>
#include <framework/base/io/virtualfilesystem.h>
#include <framework/base/platform/filesystem.h>
#include "playlist.h"
#include "common.h"

const FPath AAMP_PLAYLIST_STARRED = FPath::ConstructFilename("save:/starred.m3u");

// ----------------------------------------------------------------
// Function:	IsSupportedFormat
// Description:	N/A
// ----------------------------------------------------------------
static bool IsSupportedFormat(const FPath& Path, bool bIncludeArchive)
{
	const uint32 aSupported[] = {
		FHash32("it"),
		FHash32("xm"),
		FHash32("s3m"),
		FHash32("mtm"),
		FHash32("mod"),
		FHash32("wav"),
		FHash32("mp3"),
		FHash32("ogg"),
		FHash32("flac")
	};

	const uint32 aSupportedArchives[] = {
		FHash32("zip")
	};

	const uint32 FileExtHash = FHash32(Path.GetFileExtension().GetLowerCase());

	for (int i = F_ARRAY_LENGTH(aSupported); i--;)
	{
		if (FileExtHash == aSupported[i])
			return true;
	}
	if (bIncludeArchive)
	{
		for (int i = F_ARRAY_LENGTH(aSupportedArchives); i--;)
		{
			if (FileExtHash == aSupportedArchives[i])
				return true;
		}
	}

	return false;
}

// ----------------------------------------------------------------
// Class:		AModuleCollector
// Description:	N/A
// ----------------------------------------------------------------
class AModuleCollector : public FFileSystemWalker
{
public:
	AModuleCollector() { m_Files.Reserve(512); }

	void OnWalkFile(const FPath& BasePath, const FPath& FilePath) override
	{
		if (IsSupportedFormat(FilePath, true))
			m_Files.PushBack(BasePath + FilePath);
	}

	const FArray<FPath>& GetFiles() const { return m_Files; }

private:
	FArray<FPath> m_Files;
};

// ----------------------------------------------------------------
// Function:	APlaylist
// Description:	N/A
// ----------------------------------------------------------------
APlaylist::APlaylist() : m_iPlayingSong(-1), m_iSelectedOrder(-1), m_nFilterLevels(0)
{
	m_WorkingDirectory = FPath::ConstructDirectory(FFileSystem::GetCurrentDirectory());

	ReadStarredSongs();
}

// ----------------------------------------------------------------
// Function:	~APlaylist
// Description:	N/A
// ----------------------------------------------------------------
APlaylist::~APlaylist()
{
}

// ----------------------------------------------------------------
// Function:	Clear
// Description:	N/A
// ----------------------------------------------------------------
void APlaylist::Clear()
{
	m_Songs.Clear();
	m_Order.Clear();
	m_FilteredOrder.Clear();
}

// ----------------------------------------------------------------
// Function:	Load
// Description:	N/A
// ----------------------------------------------------------------
void APlaylist::Load(const FArray<FPath>& Songs)
{
	const int nSongsBefore = m_Songs.GetNum();
	const int nSongsAfter = nSongsBefore + Songs.GetNum();

	m_Order.Reserve(nSongsAfter);
	m_Songs.Reserve(nSongsAfter);

	for (const auto& Song : Songs)
	{
		FPath Path = Song;

		// Make path absolute
		if (Path.IsRelative())
		{
			Path = m_WorkingDirectory + Path;
			Path.Normalize();
		}

		if (Path.GetFileExtension() == "zip")
		{
			FArchiveReader ArchiveReader;
			if (ArchiveReader.Open(Path))
			{
				const int nFiles = ArchiveReader.GetNumFiles();
				for (int i = 0; i < nFiles; i++)
				{
					FPath Filename = ArchiveReader.GetFilename(i);

					if (IsSupportedFormat(Filename, false))
					{
						m_Order.PushBack(m_Order.GetNum());
						m_Songs.PushBack(FPath::ConstructDirectory(Path) + Filename);
					}
				}
			}
		}
		else
		{
			m_Order.PushBack(m_Order.GetNum());
			m_Songs.PushBack(Path);
		}
	}

	Filter(m_LastFilter);
}

// ----------------------------------------------------------------
// Function:	LoadM3U
// Description:	N/A
// ----------------------------------------------------------------
void APlaylist::LoadM3U(const FString& Filename)
{
	FUniquePtr<FReader> File = FVirtualFileSystem::OpenRead(Filename);
	if (File == nullptr)
		return;

	// A playlist is UTF-8 text, any other encoding would be read as nonsense
	const FByteOrderMark Mark = FStreamUtil::ReadBOM(*File);
	if (Mark != FByteOrderMark::NONE && Mark != FByteOrderMark::UTF8)
	{
		FLog::Error("Playlist '%s' is not UTF-8 text", Filename.GetPtr());
		return;
	}

	FString Line;
	FArray<FPath> Songs;
	Songs.Reserve(4096);

	while (!File->IsEOF())
	{
		FStreamUtil::ReadLine(*File, Line);
		Line.RemoveAll('"');

		// Skip the extended m3u metadata, a title ending in a module extension would otherwise
		// pass the format check below
		if (Line.BeginsWith("#", true))
			continue;

		const FPath Song = FPath::ConstructFilename(Line);
		if (IsSupportedFormat(Song, true))
			Songs.PushBack(Song);
	}

	Load(Songs);
}

// ----------------------------------------------------------------
// Function:	LoadPattern
// Description:	N/A
// ----------------------------------------------------------------
void APlaylist::LoadPattern(const FString& Filter, bool bRecursive)
{
	const FPath Path = FPath::ConstructFilename(Filter);

	AModuleCollector ModuleCollector;
	FFileSystem::Walk(Path.GetDirectories(), Path.GetFilename(), bRecursive, ModuleCollector);

	Load(ModuleCollector.GetFiles());
}

// ----------------------------------------------------------------
// Function:	LoadStarred
// Description:	N/A
// ----------------------------------------------------------------
void APlaylist::LoadStarred()
{
	Load(m_StarredSongs.GetArray());
}

// ----------------------------------------------------------------
// Function:	SaveM3U
// Description:	N/A
// ----------------------------------------------------------------
bool APlaylist::SaveM3U(const FString& Filename, bool bFiltered)
{
	FUniquePtr<FWriter> File = FVirtualFileSystem::OpenWrite(Filename);
	if (File == nullptr)
		return false;

	for (const auto iSong : bFiltered ? m_FilteredOrder : m_Order)
		FStreamUtil::WriteLine(*File, m_Songs[iSong].m_Path);

	return true;
}

// ----------------------------------------------------------------
// Function:	StarPlaying
// Description:	N/A
// ----------------------------------------------------------------
bool APlaylist::StarPlaying()
{
	if (m_Songs.IsValidIndex(m_iPlayingSong))
	{
		const FPath& Song = m_Songs[m_iPlayingSong].m_Path;
		const bool bStarred = m_StarredSongs.Exists(Song);

		if (bStarred)
			m_StarredSongs.Remove(Song);
		else
			m_StarredSongs.Insert(Song);

		WriteStarredSongs();

		return !bStarred;
	}

	return false;
}

// ----------------------------------------------------------------
// Function:	IsStarredSong
// Description:	N/A
// ----------------------------------------------------------------
bool APlaylist::IsStarredSong(int iOrder)
{
	return m_StarredSongs.Exists(GetSong(iOrder));
}

// ----------------------------------------------------------------
// Function:	Filter
// Description:	N/A
// ----------------------------------------------------------------
void APlaylist::Filter(const FString& Filter)
{
	const int iSelectedSong = m_FilteredOrder.IsValidIndex(m_iSelectedOrder) ? m_FilteredOrder[m_iSelectedOrder] : -1;

	FArray<FString> Keywords;
	Filter.Split(Keywords);

	m_LastFilter = Filter;
	m_FilteredOrder.Clear();
	m_FilteredOrder.Reserve(m_Order.GetNum());

	for (const auto iSong : m_Order)
	{
		if (Keywords.IsNonEmpty())
		{
			const FString& Path = m_Songs[iSong].m_Path.GetPosixString();
			const int iStart = GetDisplayNameStart(Path);

			for (const FString& Keyword : Keywords)
			{
				if (Path.FindCaseInsensitive(Keyword, iStart) == F_STRING_INVALID_POSITION)
					goto Next;
			}
		}

		m_FilteredOrder.PushBack(iSong);

	Next:;
	}

	if (!m_FilteredOrder.Find(iSelectedSong).IsValid())
		m_iSelectedOrder = 0;
}

// ----------------------------------------------------------------
// Function:	Shuffle
// Description:	N/A
// ----------------------------------------------------------------
void APlaylist::Shuffle()
{
	for (int i = m_Order.GetNum(); i--;)
		m_Order.Swap(i, FRandom::ms_Global.RandomUInt32(0, i));

	Filter(m_LastFilter);
}

// ----------------------------------------------------------------
// Function:	CompareByName
// Description:	N/A
// ----------------------------------------------------------------
bool CompareByName(const int& a, const int& b, void* pContext)
{
	const APlaylist* pPlaylist = (APlaylist*)pContext;
	const FString& PathA = pPlaylist->m_Songs[a].m_Path.GetPosixString();
	const FString& PathB = pPlaylist->m_Songs[b].m_Path.GetPosixString();
	const int iStartA = pPlaylist->GetDisplayNameStart(PathA);
	const int iStartB = pPlaylist->GetDisplayNameStart(PathB);

	return FStringTools::CompareCaseInsensitive(PathA.GetPtr() + iStartA, PathB.GetPtr() + iStartB) < 0;
}

// ----------------------------------------------------------------
// Function:	SortByName
// Description:	N/A
// ----------------------------------------------------------------
void APlaylist::SortByName()
{
	m_Order.Sort(CompareByName, this);
	Filter(m_LastFilter);
}

// ----------------------------------------------------------------
// Function:	CompareByFormat
// Description:	N/A
// ----------------------------------------------------------------
bool CompareByFormat(const int& a, const int& b, void* pContext)
{
	const APlaylist* pPlaylist = (APlaylist*)pContext;
	const char* pExtensionA = pPlaylist->m_Songs[a].m_Path.GetFileExtensionPtr();
	const char* pExtensionB = pPlaylist->m_Songs[b].m_Path.GetFileExtensionPtr();

	const int Result = FStringTools::CompareCaseInsensitive(pExtensionA, pExtensionB);
	if (Result)
		return Result < 0;

	return CompareByName(a, b, pContext);
}

// ----------------------------------------------------------------
// Function:	SortByFormat
// Description:	N/A
// ----------------------------------------------------------------
void APlaylist::SortByFormat()
{
	m_Order.Sort(CompareByFormat, this);
	Filter(m_LastFilter);
}

// ----------------------------------------------------------------
// Function:	Remove
// Description:	N/A
// ----------------------------------------------------------------
void APlaylist::Remove(int iSong)
{
	if (m_iPlayingSong == iSong)
		m_iPlayingSong = -1;
	else if (m_iPlayingSong >= iSong)
		m_iPlayingSong--;

	m_Songs.RemoveAt(iSong);
	F_VERIFY(m_Order.Remove(iSong));
	F_VERIFY(m_FilteredOrder.Remove(iSong));

	for (int& iSongInTable : m_Order)
	{
		if (iSongInTable > iSong)
			iSongInTable--;
	}
	for (int& iSongInTable : m_FilteredOrder)
	{
		if (iSongInTable > iSong)
			iSongInTable--;
	}

	m_iSelectedOrder = FClamp(m_iSelectedOrder, 0, (int)m_FilteredOrder.GetNum() - 1);
}

// ----------------------------------------------------------------
// Function:	SetNextPlaying
// Description:	N/A
// ----------------------------------------------------------------
bool APlaylist::SetNextPlaying()
{
	if (m_Songs.IsValidIndex(m_iPlayingSong))
	{
		const int iPlayingOrder = m_FilteredOrder.Find(m_iPlayingSong).GetValue() + 1;
		if (!m_FilteredOrder.IsValidIndex(iPlayingOrder))
			return false;

		m_iPlayingSong = m_FilteredOrder[iPlayingOrder];
		return true;
	}

	return false;
}

// ----------------------------------------------------------------
// Function:	SetPreviousPlaying
// Description:	N/A
// ----------------------------------------------------------------
bool APlaylist::SetPreviousPlaying()
{
	if (m_Songs.IsValidIndex(m_iPlayingSong))
	{
		const int iPlayingOrder = m_FilteredOrder.Find(m_iPlayingSong).GetValue() - 1;
		if (!m_FilteredOrder.IsValidIndex(iPlayingOrder))
			return false;

		m_iPlayingSong = m_FilteredOrder[iPlayingOrder];
		return true;
	}

	return false;
}

// ----------------------------------------------------------------
// Function:	SetPlaying
// Description:	N/A
// ----------------------------------------------------------------
bool APlaylist::SetPlaying(int iOrder)
{
	if (m_FilteredOrder.IsValidIndex(iOrder))
	{
		m_iPlayingSong = m_FilteredOrder[iOrder];
		return true;
	}

	return false;
}

// ----------------------------------------------------------------
// Function:	SetSelected
// Description:	N/A
// ----------------------------------------------------------------
void APlaylist::SetSelected(int iOrder)
{
	m_iSelectedOrder = FClamp(iOrder, 0, (int)m_FilteredOrder.GetNum() - 1);
}

// ----------------------------------------------------------------
// Function:	SetSelected
// Description:	N/A
// ----------------------------------------------------------------
int APlaylist::GetPlaying() const
{
	if (m_iPlayingSong != -1)
		return m_FilteredOrder.Find(m_iPlayingSong).GetValueOr(-1);

	return -1;
}

// ----------------------------------------------------------------
// Function:	ReadStarredSongs
// Description:	N/A
// ----------------------------------------------------------------
void APlaylist::ReadStarredSongs()
{
	FUniquePtr<FReader> File = FVirtualFileSystem::OpenRead(AAMP_PLAYLIST_STARRED);
	if (File == nullptr)
		return;

	// The starred list is UTF-8 text, any other encoding would be read as nonsense
	const FByteOrderMark Mark = FStreamUtil::ReadBOM(*File);
	if (Mark != FByteOrderMark::NONE && Mark != FByteOrderMark::UTF8)
	{
		FLog::Error("Starred song list '%s' is not UTF-8 text", AAMP_PLAYLIST_STARRED.GetPtr());

		return;
	}

	FString Line;
	while (!File->IsEOF())
	{
		FStreamUtil::ReadLine(*File, Line);

		if (Line.IsNonEmpty())
			m_StarredSongs.Insert(FPath::ConstructFilename(Line));
	}
}

// ----------------------------------------------------------------
// Function:	WriteStarredSongs
// Description:	N/A
// ----------------------------------------------------------------
void APlaylist::WriteStarredSongs()
{
	if (m_StarredSongs.IsNonEmpty())
	{
		FUniquePtr<FWriter> File = FVirtualFileSystem::OpenWrite(AAMP_PLAYLIST_STARRED);
		if (File != nullptr)
		{
			for (const auto& Song : m_StarredSongs)
				FStreamUtil::WriteLine(*File, Song);
		}
	}
	else
		FVirtualFileSystem::DeleteFile(AAMP_PLAYLIST_STARRED);
}

// ----------------------------------------------------------------
// Function:	GetDisplayNameStart
// Description:	N/A
// ----------------------------------------------------------------
int APlaylist::GetDisplayNameStart(const FString& Path) const
{
	int iStart = Path.GetLength();
	int nLevels = m_nFilterLevels;
	while (iStart > 0 && nLevels-- >= 0)
		iStart = Path.FindReverse('/', iStart - 1);

	return FMax(0, iStart);
}
