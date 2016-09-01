// ----------------------------------------------------------------
// File: playlist.h
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#pragma once

#include <framework/base/container/path.h>
#include <framework/base/container/uniquearray.h>

// ----------------------------------------------------------------
// Class:		APlaylist
// Description: N/A
// ----------------------------------------------------------------
class APlaylist
{
	friend bool CompareByName(const int& a, const int& b, void* pContext);
	friend bool CompareByFormat(const int& a, const int& b, void* pContext);

public:
	enum LStatus
	{
		STATUS_NOT_LOADED,
		STATUS_LOAD_OK,
		STATUS_LOAD_WITH_WARNINGS,
		STATUS_LOAD_FAILED
	};

	APlaylist();
	~APlaylist();

	void Clear();
	void Load(const FString& Filter, bool bRecursive);
	void Load(const FString& PlaylistFilename);
	void Load(const FPath* pSongs, int nSongs);
	void LoadStarred();
	void Filter(const FString& Filter);
	void Shuffle();
	void SortByName();
	void SortByFormat();
	void FinishLoad(const FPath& WorkingDirectory);

	void StarPlaying();
	bool IsStarredSong(int iOrder);

	void SetStatus(int iOrder, LStatus Status) { m_SongStatus[m_FilteredOrder[iOrder]] = Status; }
	bool SetNextPlaying();
	bool SetPlaying(int iOrder);
	void SetSelected(int iOrder);
	int GetPlaying() const { return m_FilteredOrder.Find(m_iPlayingSong); }
	int GetSelected() const { return m_iSelectedOrder; }

	int GetNum() const { return m_FilteredOrder.GetNum(); }
	const FPath& GetSong(int iSong) const { return m_Songs[m_FilteredOrder[iSong]]; }

	bool IsEmpty() const { return m_FilteredOrder.IsEmpty(); }
	LStatus GetStatus(int iSong) const { return m_SongStatus[m_FilteredOrder[iSong]]; }

private:
	void ReadStarredSongs();
	void WriteStarredSongs();

private:
	FArray<FPath> m_Songs;
	FArray<LStatus> m_SongStatus;
	FArray<int> m_Order;
	FArray<int> m_FilteredOrder;
	FUniqueArray<FPath> m_StarredSongs;
	FString m_LastFilter;

	int m_iPlayingSong;
	int m_iSelectedOrder;
};
