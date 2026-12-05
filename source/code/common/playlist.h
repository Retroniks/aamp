// ----------------------------------------------------------------
// File: playlist.h
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#pragma once

#include <framework/base/container/path.h>
#include "songsortkey.h"

// ----------------------------------------------------------------
// Class:		APlaylist
// Description:	List of songs with a play order, a filtered view of it and the playing and selected song
// ----------------------------------------------------------------
class APlaylist
{
	enum class LSortMode;

public:
	// Result of loading a song
	enum LStatus
	{
		STATUS_NOT_LOADED,
		STATUS_LOAD_OK,
		STATUS_LOAD_WITH_WARNINGS,
		STATUS_LOAD_FAILED
	};

	// Song in the playlist with load status
	struct LSong
	{
		LSong() = default;
		LSong(const FPath& Path) : m_Path(Path) { }

		// Absolute path, inside the archive if it is stored in one
		FPath m_Path;
		// Result of the last load
		LStatus m_Status = STATUS_NOT_LOADED;
	};

	APlaylist();
	~APlaylist() = default;

	// Remove all songs
	void Clear();
	// Add supported songs, expanding zip archives to the supported files inside them
	void Load(const FArray<FPath>& Songs);
	// Add the songs of a m3u playlist
	void LoadM3U(const FString& Filename);
	// Add the supported files that match a path glob, where ** also matches inside zip archives
	void LoadPattern(const FString& Pattern);
	// Write songs to a m3u playlist, in the filtered view or all of them
	bool SaveM3U(const FString& Filename, bool bFiltered);

	// Show only songs that contain every keyword of the text in their display name
	void Filter(const FString& FilterText);
	// Randomize the play order
	void Shuffle();
	// Sort the play order by display name
	void SortByName();
	// Sort the play order by file extension then display name
	void SortByFormat();
	// Remove song with the song index
	void Remove(int iSong);

	// Clear the playing song
	void ClearPlaying() { m_iPlayingSong = -1; }
	// Play song at the filtered order, returns false if there is none
	bool SetPlaying(int iOrder);
	// Play song with the path whatever the filter, returns false if there is none
	bool SetPlayingSong(const FPath& Path);
	// Play song after the playing one in filtered order, returns false if there is none
	bool SetNextPlaying();
	// Play song before the playing one in filtered order, returns false if there is none
	bool SetPreviousPlaying();
	// Set load status of song at the filtered order
	void SetStatus(int iOrder, LStatus Status) { m_Songs[m_FilteredOrder[iOrder]].m_Status = Status; }
	// Select song at the filtered order, clamped to list
	void SetSelected(int iOrder);
	// Set number of parent directories included in the display name of a song
	void SetDisplayDirectoryLevels(int nDirectoryLevels);

	// Get filtered order of the playing song or -1 if it is not in filtered view
	int GetPlaying() const;
	// Get path of the playing song whatever the filter or an empty path
	FPath GetPlayingSong() const;
	// Get filtered order of the selected song
	int GetSelected() const { return m_iSelectedOrder; }
	// Get number of songs in the filtered view
	int GetNum() const { return m_FilteredOrder.GetNum(); }
	// Get number of songs, whatever the filter
	int GetNumSongs() const { return m_Songs.GetNum(); }
	// Get song index of song at the filtered order
	int GetSongIndex(int iOrder) const { return m_FilteredOrder[iOrder]; }
	// Get number of parent directories included in the display name of a song
	int GetDisplayDirectoryLevels() const { return m_nDisplayDirectoryLevels; }
	// Get a number that changes whenever song indices or display names change
	uint32 GetSongsRevision() const { return m_SongsRevision; }
	// Get load status of song at the filtered order
	LStatus GetStatus(int iOrder) const { return m_Songs[m_FilteredOrder[iOrder]].m_Status; }
	// Get path of song at the filtered order
	const FPath& GetSong(int iOrder) const { return m_Songs[m_FilteredOrder[iOrder]].m_Path; }
	// Get text of the last filter
	const FString& GetFilter() const { return m_LastFilter; }

	// Check if there are no songs at all, whatever the filter
	bool IsEmpty() const { return m_Songs.IsEmpty(); }

private:
	// Rebuild order when something changed
	void Rebuild();
	// Sort order list
	void Sort(LSortMode SortMode);
	// Check that display name of the path contains every keyword
	bool MatchesKeywords(const FString& Path, const FArray<FString>& Keywords) const;
	// Play song at offset from the playing one in filtered order, returns false if there is none
	bool MovePlaying(int Delta);
	// Get start of display name in a path, which is file name with the included parent directories
	int GetDisplayNameStart(const FString& Path) const;

private:
	// All songs in load order, indexed by song index
	FArray<LSong> m_Songs;
	// Song indices in play order
	FArray<int> m_Order;
	// Song indices in play order that match the filter
	FArray<int> m_FilteredOrder;
	// Text of the last filter
	FString m_LastFilter;
	// Directory that relative song paths are made absolute from
	FPath m_WorkingDirectory;

	// Song index of the playing song or -1
	int m_iPlayingSong = -1;
	// Filtered order of the selected song or -1
	int m_iSelectedOrder = -1;
	// Number of parent directories included in the display name of a song
	int m_nDisplayDirectoryLevels = 0;
	// Changed whenever songs are added or removed or the display names change
	uint32 m_SongsRevision = 0;
};
