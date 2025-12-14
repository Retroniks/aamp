// ----------------------------------------------------------------
// File: playlist.h
//
// Copyright (C) Marcus Buretorp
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

	struct LSong
	{
		LSong() : m_Status(STATUS_NOT_LOADED) { }
		LSong(const FPath& Path) : m_Path(Path), m_Status(STATUS_NOT_LOADED) { }

		FPath m_Path;
		LStatus m_Status;
	};

	APlaylist();
	~APlaylist();

	void Clear();
	void Load(const FArray<FPath>& Songs);
	void LoadM3U(const FString& Filename);
	void LoadPattern(const FString& Filter, bool bRecursive);
	void LoadStarred();
	bool SaveM3U(const FString& Filename, bool bFiltered);

	void Filter(const FString& Filter);
	void Shuffle();
	void SortByName();
	void SortByFormat();
	void Remove(int iSong);

	bool StarPlaying();
	bool IsStarredSong(int iOrder);

	void SetStatus(int iOrder, LStatus Status) { m_Songs[m_FilteredOrder[iOrder]].m_Status = Status; }
	bool SetNextPlaying();
	bool SetPreviousPlaying();
	bool SetPlaying(int iOrder);
	void SetSelected(int iOrder);
	void SetNumFilterLevels(int n) { m_nFilterLevels = n; }

	int GetPlaying() const { return m_iPlayingSong != -1 ? m_FilteredOrder.Find(m_iPlayingSong).GetValue() : -1; }
	int GetSelected() const { return m_iSelectedOrder; }
	int GetNum() const { return m_FilteredOrder.GetNum(); }
	int GetSongIndex(int iOrder) const { return m_FilteredOrder[iOrder]; }
	LStatus GetStatus(int iOrder) const { return m_Songs[m_FilteredOrder[iOrder]].m_Status; }
	const FPath& GetSong(int iOrder) const { return m_Songs[m_FilteredOrder[iOrder]].m_Path; }
	const FString& GetFilter() const { return m_LastFilter; }

	bool IsEmpty() const { return m_Songs.IsEmpty(); }

private:
	void ReadStarredSongs();
	void WriteStarredSongs();

	int GetDisplayNameStart(const FString& Path) const;

private:
	FArray<LSong> m_Songs;
	FArray<int> m_Order;
	FArray<int> m_FilteredOrder;
	FUniqueArray<FPath> m_StarredSongs;
	FString m_LastFilter;
	FPath m_WorkingDirectory;

	int m_iPlayingSong;
	int m_iSelectedOrder;
	int m_nFilterLevels;
};
