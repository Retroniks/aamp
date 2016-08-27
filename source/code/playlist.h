// ----------------------------------------------------------------
// File: playlist.h
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#pragma once

#include <framework/base/container/path.h>

// ----------------------------------------------------------------
// Class:		APlaylist
// Description: N/A
// ----------------------------------------------------------------
class APlaylist
{
public:
	enum LStatus
	{
		STATUS_NOT_LOADED,
		STATUS_LOAD_OK,
		STATUS_LOAD_WITH_WARNINGS,
		STATUS_LOAD_FAILED
	};

	APlaylist() : m_iPlayingSong(-1), m_iSelectedOrder(-1) { }

	void Load(const char* pFilter, bool bRecursive);
	void Load(const FString& PlaylistFilename);
	void Load(const FPath* pSongs, int nSongs);
	void Filter(const FString& Filter);
	void Shuffle();
	void FinishLoad(const FPath& WorkingDirectory);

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
	FArray<FPath> m_Songs;
	FArray<LStatus> m_SongStatus;
	FArray<int> m_Order;
	FArray<int> m_FilteredOrder;

	int m_iPlayingSong;
	int m_iSelectedOrder;
};
