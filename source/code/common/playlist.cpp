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

#ifdef F_PLATFORM_WINDOWS
const FString AAMP_FILE_STARRED = FStringTools::ExpandEnvironmentVariables("%USERPROFILE%/aamp-starred.m3u");
#else
const char * AAMP_FILE_STARRED = "~/aamp-starred.m3u";
#endif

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
// Function:	APlaylist
// Description: N/A
// ----------------------------------------------------------------
APlaylist::APlaylist() : m_iPlayingSong(-1), m_iSelectedOrder(-1)
{
	ReadStarredSongs();
}

// ----------------------------------------------------------------
// Function:	~APlaylist
// Description: N/A
// ----------------------------------------------------------------
APlaylist::~APlaylist()
{
}

// ----------------------------------------------------------------
// Function:	Clear
// Description: N/A
// ----------------------------------------------------------------
void APlaylist::Clear()
{
	m_Songs.Clear();
	m_SongStatus.Clear();
	m_Order.Clear();
	m_FilteredOrder.Clear();
}

// ----------------------------------------------------------------
// Function:	Load
// Description: N/A
// ----------------------------------------------------------------
void APlaylist::Load(const FString& Filter, bool bRecursive)
{
	AModuleCollectWalker ModuleCollector;
	FFileSystem::Walk(FPath::FilenameConstruct(Filter), bRecursive, &ModuleCollector);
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
// Function:	LoadStarred
// Description: N/A
// ----------------------------------------------------------------
void APlaylist::LoadStarred()
{
	Load(m_StarredSongs.GetPtr(), m_StarredSongs.GetNum());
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
// Function:	StarPlaying
// Description: N/A
// ----------------------------------------------------------------
void APlaylist::StarPlaying()
{
	const int iPlaying = GetPlaying();
	if (iPlaying < GetNum())
	{
		const FPath& Song = GetSong(iPlaying);
		if (m_StarredSongs.Exists(Song))
			m_StarredSongs.Remove(Song);
		else
			m_StarredSongs.Insert(Song);

		WriteStarredSongs();
	}
}

// ----------------------------------------------------------------
// Function:	IsStarredSong
// Description: N/A
// ----------------------------------------------------------------
bool APlaylist::IsStarredSong(int iOrder)
{
	return m_StarredSongs.Exists(GetSong(iOrder));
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

	m_LastFilter = Filter;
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

	Filter(m_LastFilter);
}

// ----------------------------------------------------------------
// Function:	CompareByName
// Description: N/A
// ----------------------------------------------------------------
static bool CompareByName(const int& a, const int& b, void* pContext)
{
	const APlaylist* pPlaylist = (APlaylist*)pContext;
	return pPlaylist->m_Songs[a].GetFilename().GetString().CompareCaseInsensitive(pPlaylist->m_Songs[b].GetFilename()) < 0;
}

// ----------------------------------------------------------------
// Function:	SortByName
// Description: N/A
// ----------------------------------------------------------------
void APlaylist::SortByName()
{
	m_Order.Sort(CompareByName, this);
	Filter(m_LastFilter);
}

// ----------------------------------------------------------------
// Function:	CompareByFormat
// Description: N/A
// ----------------------------------------------------------------
bool CompareByFormat(const int& a, const int& b, void* pContext)
{
	const APlaylist* pPlaylist = (APlaylist*)pContext;
	const int Result = pPlaylist->m_Songs[a].GetFileExtension().CompareCaseInsensitive(pPlaylist->m_Songs[b].GetFileExtension());
	if (Result)
		return Result < 0;

	return CompareByName(a, b, pContext);
}

// ----------------------------------------------------------------
// Function:	SortByFormat
// Description: N/A
// ----------------------------------------------------------------
void APlaylist::SortByFormat()
{
	m_Order.Sort(CompareByFormat, this);
	Filter(m_LastFilter);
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

// ----------------------------------------------------------------
// Function:	ReadStarredSongs
// Description: N/A
// ----------------------------------------------------------------
void APlaylist::ReadStarredSongs()
{
	FBlockFileReader File(AAMP_FILE_STARRED);
	if (File.IsReady())
	{
		FString Line;
		while (!File.IsEOF())
		{
			FStreamUtil::ReadLine(File, Line);
			m_StarredSongs.Insert(FPath::FilenameConstruct(Line));
		}
	}
}

// ----------------------------------------------------------------
// Function:	WriteStarredSongs
// Description: N/A
// ----------------------------------------------------------------
void APlaylist::WriteStarredSongs()
{
	if (m_StarredSongs.IsNonEmpty())
	{
		FBlockFileWriter File(AAMP_FILE_STARRED);
		if (File.IsReady())
		{
			for (const auto& Song : m_StarredSongs)
				FStreamUtil::WriteLine(File, Song);
		}
	}
	else
		FFileSystem::FileDelete(AAMP_FILE_STARRED);
}
