// ----------------------------------------------------------------
// File: songarchiveloader.h
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#pragma once

#include <framework/base/io/stream.h>
#include <framework/base/io/archive.h>
#include <framework/base/types/uniqueptr.h>
#include <framework/base/container/path.h>

class FModuleSong;
struct FModulePreferences;

// ----------------------------------------------------------------
// Class:		ASongArchiveLoader
// Description:	Utility class for opening songs from disk or zip archives
// ----------------------------------------------------------------
class ASongArchiveLoader
{
public:
	// Open a song from disk file system or ZIP archives
	FUniquePtr<FReader> Open(const FPath& SongPath);
	// Load a song with optional quiet logging, or return nullptr on failure
	FUniquePtr<FModuleSong> Load(const FPath& SongPath, const FModulePreferences& Preferences, bool bQuiet);

private:
	FArchiveReader m_ArchiveReader;
};
