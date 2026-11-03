// ----------------------------------------------------------------
// File: songwidgetcache.h
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#pragma once

#include <framework/base/container/hashmap.h>
#include <framework/base/container/propertykey.h>
#include "../common/playlist.h"

class APlaylistSongWidget;

// ----------------------------------------------------------------
// Class:		ASongWidgetCache
// Description:	The list item of every song in the playlist
// ----------------------------------------------------------------
class ASongWidgetCache
{
public:
	// Release every item if the playlist changed its song indices or display names since they were created
	void Sync(const APlaylist& Playlist);
	// Get the item of the song at the filtered order, creating it if there is none
	FSharedPtr<APlaylistSongWidget> Get(FUserInterface* pUI, const APlaylist& Playlist, int iOrder);

private:
	// Items by song index, null until first used
	FArray<FSharedPtr<APlaylistSongWidget>> m_Items;
	// Icon brush key by lowercase file extension
	FHashMap<FString, FHashKey> m_ExtensionIcons;
	// Songs revision of the playlist the items were created for
	uint32 m_SongsRevision = 0;
};
