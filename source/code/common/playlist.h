// ----------------------------------------------------------------
// File: playlist.h
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#pragma once

#include <framework/base/container/path.h>

// ----------------------------------------------------------------
// Class:		APlaylist
// Description:	A list of songs with a play order, a filtered view of it and the playing and selected song
// ----------------------------------------------------------------
class APlaylist
{
public:
	// Result of loading a song
	enum LStatus
	{
		// The song has not been loaded
		STATUS_NOT_LOADED,
		// The song loaded without warnings
		STATUS_LOAD_OK,
		// The song loaded but logged warnings
		STATUS_LOAD_WITH_WARNINGS,
		// The song failed to load
		STATUS_LOAD_FAILED
	};

	// A song in the playlist and its load status
	struct LSong
	{
		LSong() = default;
		LSong(const FPath& Path) : m_Path(Path) { }

		// Absolute path of the song, inside the archive if it is stored in one
		FPath m_Path;
		// Result of the last load
		LStatus m_Status = STATUS_NOT_LOADED;
	};

	APlaylist();
	~APlaylist() = default;

	// Remove all songs
	void Clear();
	// Add the supported songs, expanding zip archives to the supported files inside them
	void Load(const FArray<FPath>& Songs);
	// Add the songs of a m3u playlist
	void LoadM3U(const FString& Filename);
	// Add the supported files that match a path glob, where ** also matches inside zip archives
	void LoadPattern(const FString& Pattern);
	// Write the songs to a m3u playlist, in the filtered view or all of them
	bool SaveM3U(const FString& Filename, bool bFiltered);

	// Show only the songs that contain every keyword of the text in their display name
	void Filter(const FString& FilterText);
	// Randomize the play order
	void Shuffle();
	// Sort the play order by display name
	void SortByName();
	// Sort the play order by file extension then display name
	void SortByFormat();
	// Remove the song with the song index
	void Remove(int iSong);

	// Set the load status of the song at the filtered order
	void SetStatus(int iOrder, LStatus Status) { m_Songs[m_FilteredOrder[iOrder]].m_Status = Status; }
	// Play the song at the filtered order, returns false if there is none
	bool SetPlaying(int iOrder);
	// Play the song after the playing one in the filtered order, returns false if there is none
	bool SetNextPlaying();
	// Play the song before the playing one in the filtered order, returns false if there is none
	bool SetPreviousPlaying();
	// Select the song at the filtered order, clamped to the list
	void SetSelected(int iOrder);
	// Set the number of parent directories included in the display name of a song
	void SetDisplayDirectoryLevels(int nDirectoryLevels);

	// Get the filtered order of the playing song or -1 if it is not in the filtered view
	int GetPlaying() const;
	// Get the filtered order of the selected song
	int GetSelected() const { return m_iSelectedOrder; }
	// Get the number of songs in the filtered view
	int GetNum() const { return m_FilteredOrder.GetNum(); }
	// Get the number of songs, whatever the filter
	int GetNumSongs() const { return m_Songs.GetNum(); }
	// Get a number that changes whenever the song indices or the display names change
	uint32 GetSongsRevision() const { return m_SongsRevision; }
	// Get the song index of the song at the filtered order
	int GetSongIndex(int iOrder) const { return m_FilteredOrder[iOrder]; }
	// Get the number of parent directories included in the display name of a song
	int GetDisplayDirectoryLevels() const { return m_nDisplayDirectoryLevels; }
	// Get the load status of the song at the filtered order
	LStatus GetStatus(int iOrder) const { return m_Songs[m_FilteredOrder[iOrder]].m_Status; }
	// Get the path of the song at the filtered order
	const FPath& GetSong(int iOrder) const { return m_Songs[m_FilteredOrder[iOrder]].m_Path; }
	// Get the text of the last filter
	const FString& GetFilter() const { return m_LastFilter; }

	// Check if there are no songs at all, whatever the filter
	bool IsEmpty() const { return m_Songs.IsEmpty(); }

private:
	// Check that the path contains every keyword in its display name
	bool MatchesKeywords(const FString& Path, const FArray<FString>& Keywords) const;
	// Play the song at the offset from the playing one in the filtered order, returns false if there is none
	bool MovePlaying(int Delta);
	// Get the start of the display name in a path, which is the last file name and the filter levels directories above it
	int GetDisplayNameStart(const FString& Path) const;

	// Compare two song indices by display name
	static bool CompareByName(const int& a, const int& b, void* pContext);
	// Compare two song indices by file extension then display name
	static bool CompareByFormat(const int& a, const int& b, void* pContext);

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
