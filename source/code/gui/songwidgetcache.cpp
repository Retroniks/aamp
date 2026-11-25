// ----------------------------------------------------------------
// File: songwidgetcache.cpp
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#include "playlistsongwidget.h"
#include "songwidgetcache.h"

// ----------------------------------------------------------------
// Function:	Sync
// Description:	N/A
// ----------------------------------------------------------------
void ASongWidgetCache::Sync(const APlaylist& Playlist)
{
	if (m_SongsRevision == Playlist.GetSongsRevision() && m_Items.GetNum() == Playlist.GetNumSongs())
		return;

	m_Items.Clear();
	m_Items.SetNum(Playlist.GetNumSongs());
	m_Items.OptimizeCapacity();
	m_SongsRevision = Playlist.GetSongsRevision();
}

// ----------------------------------------------------------------
// Function:	Get
// Description:	N/A
// ----------------------------------------------------------------
FSharedPtr<APlaylistSongWidget> ASongWidgetCache::Get(FUserInterface* pUI, const APlaylist& Playlist, int iOrder)
{
	const int iSong = Playlist.GetSongIndex(iOrder);
	F_ASSERT_MSG(m_Items.IsValidIndex(iSong), "Sync the cache with the playlist before getting items");

	FSharedPtr<APlaylistSongWidget>& rItem = m_Items[iSong];
	if (rItem != nullptr)
		return rItem;

	FPath Filename = Playlist.GetSong(iOrder).GetTail(Playlist.GetDisplayDirectoryLevels());
	Filename.MakeLowerCase();

	const FString Extension = Filename.GetFileExtension();
	Filename.StripFileExtension();

	FHashMap<FString, FHashKey>::LIterator Icon = m_ExtensionIcons.Find(Extension);
	if (!Icon.IsValid())
	{
		m_ExtensionIcons.Insert(Extension, FHashKey("Icon." + Extension));
		Icon = m_ExtensionIcons.Find(Extension);
	}

	// Create the item without a parent so that setting it up does not rearrange or repaint the widget tree
	rItem = FWidget::New<APlaylistSongWidget>(pUI);
	rItem->SetStyle("Playlist.Item");
	rItem->SetText(Filename);
	rItem->SetSongIndex(iSong);
	rItem->SetPrefixIcon(0, *Icon);

	return rItem;
}
