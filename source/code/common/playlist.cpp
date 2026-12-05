// ----------------------------------------------------------------
// File: playlist.cpp
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#include <framework/base/hash/hash.h>
#include <framework/base/random/random.h>
#include <framework/base/io/archive.h>
#include <framework/base/io/archiveutil.h>
#include <framework/base/io/stream.h>
#include <framework/base/io/streamutil.h>
#include <framework/base/io/virtualfilesystem.h>
#include <framework/base/platform/filesystem.h>
#include "playlist.h"
#include "common.h"

// How to sort
enum class APlaylist::LSortMode
{
	NAME,
	FORMAT
};

// ----------------------------------------------------------------
// Function:	IsSupportedFormat
// Description:	Checks extensions and optionally accepts ZIP files
// ----------------------------------------------------------------
static bool IsSupportedFormat(const FPath& Path, bool bIncludeArchive)
{
	constexpr const char* aSupportedArchiveFileTypes[] = {
		"zip"
	};

	const FString FileExtension = Path.GetFileExtension().GetLowerCase();
	for (int i = F_ARRAY_LENGTH(A_SUPPORTED_FILE_TYPES); i--;)
	{
		if (FileExtension == A_SUPPORTED_FILE_TYPES[i])
			return true;
	}

	if (bIncludeArchive)
	{
		for (int i = F_ARRAY_LENGTH(aSupportedArchiveFileTypes); i--;)
		{
			if (FileExtension == aSupportedArchiveFileTypes[i])
				return true;
		}
	}

	return false;
}

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

// ----------------------------------------------------------------
// Function:	APlaylist
// Description:	N/A
// ----------------------------------------------------------------
APlaylist::APlaylist() : m_WorkingDirectory(FPath::ConstructDirectory(FFileSystem::GetCurrentDirectory()))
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
	m_iPlayingSong = -1;
	m_SongsRevision++;
}

// ----------------------------------------------------------------
// Function:	Load
// Description:	Adds supported songs from disk or ZIPs and refilters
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

		if (Path.GetFileExtension().CompareCaseInsensitive("zip") == 0)
		{
			FArchiveReader ArchiveReader;
			if (ArchiveReader.Open(Path))
			{
				const int nFiles = ArchiveReader.GetNumFiles();
				for (int i = 0; i < nFiles; i++)
				{
					const FPath Filename = ArchiveReader.GetFilename(i);

					if (IsSupportedFormat(Filename, false))
					{
						m_Order.PushBack(m_Order.GetNum());
						m_Songs.PushBack(FPath::ConstructDirectory(Path) + Filename);
					}
				}
			}
		}
		else if (IsSupportedFormat(Path, false))
		{
			m_Order.PushBack(m_Order.GetNum());
			m_Songs.PushBack(Path);
		}
	}

	m_SongsRevision++;

	Rebuild();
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

		// Skip the extended m3u metadata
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
void APlaylist::LoadPattern(const FString& Pattern)
{
	const FUniqueArray<FPath> Files = FArchiveUtil::CollectGlob(Pattern, false);

	FArray<FPath> Songs;
	Songs.Reserve(Files.GetNum());
	for (const FPath& File : Files)
	{
		if (IsSupportedFormat(File, true))
			Songs.PushBack(File);
	}

	Load(Songs);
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
// Function:	Filter
// Description:	N/A
// ----------------------------------------------------------------
void APlaylist::Filter(const FString& FilterText)
{
	if (m_LastFilter != FilterText)
	{
		m_LastFilter = FilterText;

		Rebuild();
	}
}

// ----------------------------------------------------------------
// Function:	Shuffle
// Description:	N/A
// ----------------------------------------------------------------
void APlaylist::Shuffle()
{
	for (int i = m_Order.GetNum(); i--;)
		m_Order.Swap(i, FRandom::ms_Global.RandomUInt32(0, i));

	Rebuild();
}

// ----------------------------------------------------------------
// Function:	SortByName
// Description:	N/A
// ----------------------------------------------------------------
void APlaylist::SortByName()
{
	Sort(LSortMode::NAME);
	Rebuild();
}

// ----------------------------------------------------------------
// Function:	SortByFormat
// Description:	N/A
// ----------------------------------------------------------------
void APlaylist::SortByFormat()
{
	Sort(LSortMode::FORMAT);
	Rebuild();
}

// ----------------------------------------------------------------
// Function:	Remove
// Description:	Renumbers indices after the removed song
// ----------------------------------------------------------------
void APlaylist::Remove(int iSong)
{
	if (m_iPlayingSong == iSong)
		m_iPlayingSong = -1;
	else if (m_iPlayingSong >= iSong)
		m_iPlayingSong--;

	m_Songs.RemoveAt(iSong);
	m_SongsRevision++;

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

	m_iSelectedOrder = FClamp(m_iSelectedOrder, 0, int(m_FilteredOrder.GetNum()) - 1);
}

// ----------------------------------------------------------------
// Function:	SetPlaying
// Description:	N/A
// ----------------------------------------------------------------
bool APlaylist::SetPlaying(int iOrder)
{
	if (!m_FilteredOrder.IsValidIndex(iOrder))
		return false;

	m_iPlayingSong = m_FilteredOrder[iOrder];

	return true;
}

// ----------------------------------------------------------------
// Function:	SetPlayingSong
// Description:	N/A
// ----------------------------------------------------------------
bool APlaylist::SetPlayingSong(const FPath& Path)
{
	const FValidatedIndex iSong = m_Songs.Find([&Path](const LSong& Song) { return Song.m_Path == Path; });
	m_iPlayingSong = iSong.GetValueOr(-1);

	return iSong.IsValid();
}

// ----------------------------------------------------------------
// Function:	SetNextPlaying
// Description:	N/A
// ----------------------------------------------------------------
bool APlaylist::SetNextPlaying()
{
	return MovePlaying(1);
}

// ----------------------------------------------------------------
// Function:	SetPreviousPlaying
// Description:	N/A
// ----------------------------------------------------------------
bool APlaylist::SetPreviousPlaying()
{
	return MovePlaying(-1);
}

// ----------------------------------------------------------------
// Function:	SetSelected
// Description:	N/A
// ----------------------------------------------------------------
void APlaylist::SetSelected(int iOrder)
{
	m_iSelectedOrder = FClamp(iOrder, 0, int(m_FilteredOrder.GetNum()) - 1);
}

// ----------------------------------------------------------------
// Function:	SetDisplayDirectoryLevels
// Description:	N/A
// ----------------------------------------------------------------
void APlaylist::SetDisplayDirectoryLevels(int nDirectoryLevels)
{
	const int nLevels = FMax(0, nDirectoryLevels);
	if (nLevels != m_nDisplayDirectoryLevels)
	{
		m_nDisplayDirectoryLevels = nLevels;
		m_SongsRevision++;

		Rebuild();
	}
}

// ----------------------------------------------------------------
// Function:	GetPlaying
// Description:	N/A
// ----------------------------------------------------------------
int APlaylist::GetPlaying() const
{
	if (m_iPlayingSong == -1)
		return -1;

	return m_FilteredOrder.Find(m_iPlayingSong).GetValueOr(-1);
}

// ----------------------------------------------------------------
// Function:	GetPlayingSong
// Description:	N/A
// ----------------------------------------------------------------
FPath APlaylist::GetPlayingSong() const
{
	return m_Songs.IsValidIndex(m_iPlayingSong) ? m_Songs[m_iPlayingSong].m_Path : FPath();
}

// ----------------------------------------------------------------
// Function:	Rebuild
// Description:	N/A
// ----------------------------------------------------------------
void APlaylist::Rebuild()
{
	const int iSelectedSong = m_FilteredOrder.IsValidIndex(m_iSelectedOrder) ? m_FilteredOrder[m_iSelectedOrder] : -1;

	FArray<FString> Keywords;
	m_LastFilter.Split(Keywords);

	if (Keywords.IsEmpty())
	{
		m_FilteredOrder = m_Order;
	}
	else
	{
		m_FilteredOrder.Clear();
		m_FilteredOrder.Reserve(m_Order.GetNum());

		for (const auto iSong : m_Order)
		{
			if (MatchesKeywords(m_Songs[iSong].m_Path.GetPosixString(), Keywords))
				m_FilteredOrder.PushBack(iSong);
		}
	}

	// Keep the selected song selected where it moved to
	m_iSelectedOrder = m_FilteredOrder.Find(iSelectedSong).GetValueOr(0);
}

// ----------------------------------------------------------------
// Function:	Sort
// Description:	N/A
// ----------------------------------------------------------------
void APlaylist::Sort(LSortMode SortMode)
{
	FArray<ASongSortKey> Keys;
	Keys.Reserve(m_Order.GetNum());

	for (const auto iSong : m_Order)
	{
		const FPath& Path = m_Songs[iSong].m_Path;
		const FString& PosixPath = Path.GetPosixString();
		const char* pName = PosixPath.GetPtr() + GetDisplayNameStart(PosixPath);

		Keys.PushBack(ASongSortKey(iSong, pName, SortMode == LSortMode::FORMAT ? Path.GetFileExtensionPtr() : nullptr));
	}

	Keys.Sort(ASongSortKey::Compare);

	for (int i = 0; i < Keys.GetNum(); i++)
		m_Order[i] = Keys[i].m_iSong;
}

// ----------------------------------------------------------------
// Function:	MatchesKeywords
// Description:	N/A
// ----------------------------------------------------------------
bool APlaylist::MatchesKeywords(const FString& Path, const FArray<FString>& Keywords) const
{
	if (Keywords.IsEmpty())
		return true;

	const int iStart = GetDisplayNameStart(Path);

	for (const FString& Keyword : Keywords)
	{
		if (Path.FindCaseInsensitive(Keyword, iStart) == F_STRING_INVALID_POSITION)
			return false;
	}

	return true;
}

// ----------------------------------------------------------------
// Function:	MovePlaying
// Description:	N/A
// ----------------------------------------------------------------
bool APlaylist::MovePlaying(int Delta)
{
	if (!m_Songs.IsValidIndex(m_iPlayingSong))
		return false;

	const FValidatedIndex PlayingOrder = m_FilteredOrder.Find(m_iPlayingSong);

	int iNextPlayingOrder;
	if (PlayingOrder.IsValid())
	{
		iNextPlayingOrder = PlayingOrder.GetValue() + Delta;
	}
	else
	{
		iNextPlayingOrder = Delta > 0 ? 0 : m_FilteredOrder.GetNum() - 1;
	}

	if (m_FilteredOrder.IsValidIndex(iNextPlayingOrder))
	{
		m_iPlayingSong = m_FilteredOrder[iNextPlayingOrder];

		return true;
	}
	else
	{
		m_iPlayingSong = -1;

		return false;
	}
}

// ----------------------------------------------------------------
// Function:	GetDisplayNameStart
// Description:	N/A
// ----------------------------------------------------------------
int APlaylist::GetDisplayNameStart(const FString& Path) const
{
	int iStart = Path.GetLength();
	int nLevels = m_nDisplayDirectoryLevels;
	while (iStart > 0 && nLevels-- >= 0)
		iStart = Path.FindReverse('/', iStart - 1);

	return FMax(0, iStart);
}
