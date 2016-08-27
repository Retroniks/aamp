// ----------------------------------------------------------------
// File: playlist.cpp
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#include <framework/base/random/random.h>
#include <framework/base/stream/file.h>
#include <framework/base/stream/filesystem.h>
#include <framework/base/stream/streamutil.h>
#include "playlist.h"

// ----------------------------------------------------------------
// Function:	IsSupportedFile
// Description: N/A
// ----------------------------------------------------------------
static bool IsSupportedFile(const FPath& Path)
{
	const FString FileExt = Path.GetFileExtension().GetLowerCase();
	return FileExt == "xm" || FileExt == "s3m" || FileExt == "mtm" || FileExt == "mod";
}

// ----------------------------------------------------------------
// Class:		AModuleCollectWalker
// Description: N/A
// ----------------------------------------------------------------
class AModuleCollectWalker : public FFileCollectWalker
{
public:
	AModuleCollectWalker() : FFileCollectWalker(true, 512) { }

	void OnWalkFile(const FPath& ParentDirectory, const FPath& Name) override
	{
		if (IsSupportedFile(Name))
			FFileCollectWalker::OnWalkFile(ParentDirectory, Name);
	}
};

// ----------------------------------------------------------------
// Function:	Load
// Description: N/A
// ----------------------------------------------------------------
void APlaylist::Load(const char* pFilter, bool bRecursive)
{
	AModuleCollectWalker ModuleCollector;
	FFileSystem::Walk(FPath::FilenameConstruct(pFilter), bRecursive, &ModuleCollector);
	Load(ModuleCollector.GetPtr(), ModuleCollector.GetNum());
}

// ----------------------------------------------------------------
// Function:	Load
// Description: N/A
// ----------------------------------------------------------------
void APlaylist::Load(const FString& PlaylistFilename)
{
	FBlockFileReader File(PlaylistFilename);
	if (File.IsReady())
	{
		FString Line;
		FArray<FPath> Songs;
		Songs.Reserve(1024);

		while (!File.IsEOF())
		{
			FStreamUtil::ReadLine(File, Line);
			Line.RemoveAll('"');

			const FPath Song = FPath::FilenameConstruct(Line);
			if (IsSupportedFile(Song))
				Songs.PushBack(Song);
		}

		Load(Songs.GetPtr(), Songs.GetNum());
	}
}

// ----------------------------------------------------------------
// Function:	Load
// Description: N/A
// ----------------------------------------------------------------
void APlaylist::Load(const FPath* pSongs, int nSongs)
{
	const int nSongsBefore = m_Songs.GetNum();
	const int nSongsAfter = nSongsBefore + nSongs;

	m_Order.Reserve(nSongsAfter);
	m_Songs.Reserve(nSongsAfter);
	m_SongStatus.SetNum(nSongsAfter, STATUS_NOT_LOADED);

	for (int i = 0; i < nSongs; i++)
	{
		m_Order.PushBack(m_Order.GetNum());
		m_Songs.PushBack(pSongs[i]);
	}

	Filter("");
}

// ----------------------------------------------------------------
// Function:	FinishLoad
// Description: N/A
// ----------------------------------------------------------------
void APlaylist::FinishLoad(const FPath& WorkingDirectory)
{
	for (FPath& rSong : m_Songs)
	{
		// Make path absolute
		if (rSong.IsRelative())
		{
			rSong = WorkingDirectory + rSong;
			rSong.CleanUp();
		}

		// Store every filename in lower case on Windows
#ifdef F_PLATFORM_WINDOWS
		rSong.MakeLowerCase();
#endif
	}
}

// ----------------------------------------------------------------
// Function:	Filter
// Description: N/A
// ----------------------------------------------------------------
void APlaylist::Filter(const FString& Filter)
{
	const int iSelectedSong = m_FilteredOrder.IsValidIndex(m_iSelectedOrder) ? m_FilteredOrder[m_iSelectedOrder] : -1;

	FArray<FString> Keywords;
	Filter.Split(Keywords);

	m_FilteredOrder.Clear();
	m_FilteredOrder.Reserve(m_Order.GetNum());

	for (const int iSong : m_Order)
	{
		const FString Filename = FPath::FilenameConstruct(m_Songs[iSong]).GetFilename();
		bool bMatch = true;

		for (const FString& Keyword : Keywords)
		{
			if (Filename.FindNoCase(Keyword) == F_STRING_INVALID_POSITION)
			{
				bMatch = false;
				break;
			}
		}

		if (bMatch)
			m_FilteredOrder.PushBack(iSong);
	}

	if (m_FilteredOrder.Find(iSelectedSong) == -1)
		m_iSelectedOrder = 0;
}

// ----------------------------------------------------------------
// Function:	Shuffle
// Description: N/A
// ----------------------------------------------------------------
void APlaylist::Shuffle()
{
	FArray<int> NewOrderTable;
	NewOrderTable.Reserve(m_Order.GetNum());

	while (m_Order.GetNum() > 0)
	{
		const int iRandom = FRandom::ms_Global.RandomUInt32(m_Order.GetNum() - 1);

		NewOrderTable.PushBack(m_Order[iRandom]);
		m_Order.RemoveAtSwap(iRandom);
	}

	m_Order = NewOrderTable;

	Filter("");
}

// ----------------------------------------------------------------
// Function:	SetNextPlaying
// Description: N/A
// ----------------------------------------------------------------
bool APlaylist::SetNextPlaying()
{
	if (m_Songs.IsValidIndex(m_iPlayingSong))
	{
		const int iPlayingOrder = m_FilteredOrder.Find(m_iPlayingSong) + 1;
		if (!m_FilteredOrder.IsValidIndex(iPlayingOrder))
			return false;

		m_iPlayingSong = m_FilteredOrder[iPlayingOrder];
		return true;
	}

	return false;
}

// ----------------------------------------------------------------
// Function:	SetPlaying
// Description: N/A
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
// Description: N/A
// ----------------------------------------------------------------
void APlaylist::SetSelected(int iOrder)
{
	m_iSelectedOrder = FClamp(iOrder, 0, m_FilteredOrder.GetNum() - 1);
}
