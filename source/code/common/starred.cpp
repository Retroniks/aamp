// ----------------------------------------------------------------
// File: starred.cpp
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#include <framework/base/io/stream.h>
#include <framework/base/io/streamutil.h>
#include <framework/base/io/virtualfilesystem.h>
#include "starred.h"

static const FPath AAMP_PLAYLIST_STARRED = FPath::ConstructFilename("save:/starred.m3u");

// ----------------------------------------------------------------
// Function:	Toggle
// Description:	N/A
// ----------------------------------------------------------------
bool AStarredSongs::Toggle(const FPath& Song)
{
	EnsureRead();

	const bool bStarred = m_SongLookup.Remove(Song.GetPosixString());

	if (bStarred)
		m_Songs.Remove(Song);
	else
	{
		m_Songs.PushBack(Song);
		m_SongLookup.Insert(Song.GetPosixString());
	}

	Write();

	return !bStarred;
}

// ----------------------------------------------------------------
// Function:	IsStarred
// Description:	N/A
// ----------------------------------------------------------------
bool AStarredSongs::IsStarred(const FPath& Song)
{
	EnsureRead();

	return m_SongLookup.Exists(Song.GetPosixString());
}

// ----------------------------------------------------------------
// Function:	GetSongs
// Description:	N/A
// ----------------------------------------------------------------
const FArray<FPath>& AStarredSongs::GetSongs()
{
	EnsureRead();

	return m_Songs;
}

// ----------------------------------------------------------------
// Function:	EnsureRead
// Description:	N/A
// ----------------------------------------------------------------
void AStarredSongs::EnsureRead()
{
	if (m_bRead)
		return;

	Read();
	m_bRead = true;
}

// ----------------------------------------------------------------
// Function:	Read
// Description:	N/A
// ----------------------------------------------------------------
void AStarredSongs::Read()
{
	FUniquePtr<FReader> File = FVirtualFileSystem::OpenRead(AAMP_PLAYLIST_STARRED);
	if (File == nullptr)
		return;

	// The starred list is UTF-8 text, any other encoding would be read as nonsense
	const FByteOrderMark Mark = FStreamUtil::ReadBOM(*File);
	if (Mark != FByteOrderMark::NONE && Mark != FByteOrderMark::UTF8)
	{
		FLog::Error("Starred song list '%s' is not UTF-8 text", AAMP_PLAYLIST_STARRED.GetPtr());

		return;
	}

	FString Line;
	while (!File->IsEOF())
	{
		FStreamUtil::ReadLine(*File, Line);

		if (Line.IsNonEmpty())
		{
			const FPath Song = FPath::ConstructFilename(Line);
			if (m_SongLookup.Insert(Song.GetPosixString()))
				m_Songs.PushBack(Song);
		}
	}
}

// ----------------------------------------------------------------
// Function:	Write
// Description:	N/A
// ----------------------------------------------------------------
void AStarredSongs::Write()
{
	if (m_Songs.IsEmpty())
	{
		FVirtualFileSystem::DeleteFile(AAMP_PLAYLIST_STARRED);
		return;
	}

	FUniquePtr<FWriter> File = FVirtualFileSystem::OpenWrite(AAMP_PLAYLIST_STARRED);
	if (File == nullptr)
		return;

	for (const auto& Song : m_Songs)
		FStreamUtil::WriteLine(*File, Song);
}
