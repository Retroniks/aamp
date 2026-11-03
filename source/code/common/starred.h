// ----------------------------------------------------------------
// File: starred.h
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#pragma once

#include <framework/base/container/array.h>
#include <framework/base/container/hashset.h>
#include <framework/base/container/path.h>

// ----------------------------------------------------------------
// Class:		AStarredSongs
// Description:	The songs the user has starred, stored in save:/starred.m3u and shared by all playlists
// ----------------------------------------------------------------
class AStarredSongs
{
public:
	// Star the song or unstar it if it is starred and write the file, returns true if it is starred now
	bool Toggle(const FPath& Song);
	// Check if the song is starred
	bool IsStarred(const FPath& Song);
	// Get all starred songs in the order they were starred
	const FArray<FPath>& GetSongs();

private:
	// Read the file on first use since the save directory is not mounted when the application is constructed
	void EnsureRead();
	// Read the starred songs from the file
	void Read();
	// Write the starred songs to the file or delete it if there are none
	void Write();

private:
	// The starred songs in the order they were starred
	FArray<FPath> m_Songs;
	// The paths of the starred songs for a fast lookup
	FHashSet<FString> m_SongLookup;

	// Set when the file has been read
	bool m_bRead = false;
};
