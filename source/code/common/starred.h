// ----------------------------------------------------------------
// File: starred.h
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#pragma once

#include <framework/base/container/path.h>
#include <framework/base/container/uniquearray.h>

// ----------------------------------------------------------------
// Class:		AStarredSongs
// Description:	The songs the user has starred, stored in save:/starred.m3u and shared by all playlists
// ----------------------------------------------------------------
class AStarredSongs
{
public:
	// Star the song or unstar it if it is starred and write the file, returns true if it is starred now
	bool Toggle(const FPath& Song);

	// Get all starred songs
	const FArray<FPath>& GetSongs();

	// Check if the song is starred
	bool IsStarred(const FPath& Song);

private:
	// Read the file on first use since the save directory is not mounted when the application is constructed
	void EnsureRead();
	// Read the starred songs from the file
	void Read();
	// Write the starred songs to the file or delete it if there are none
	void Write();

private:
	// The starred songs
	FUniqueArray<FPath> m_Songs;

	// Set when the file has been read
	bool m_bRead = false;
};
