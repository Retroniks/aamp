// ----------------------------------------------------------------
// File: songarchiveloader.cpp
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#include <framework/base/io/filestream.h>
#include <framework/base/log/threadlogger.h>
#include <framework/audio/mod/replayer/mod.h>
#include "songarchiveloader.h"

// ----------------------------------------------------------------
// Function:	Open
// Description:	Open a song from disk and fall back to a zip archive
// ----------------------------------------------------------------
FUniquePtr<FReader> ASongArchiveLoader::Open(const FPath& SongPath)
{
	FUniquePtr<FReader> Reader(new FBlockFileReader(SongPath));

	if (!Reader->IsReady())
		Reader = m_ArchiveReader.OpenFile(SongPath.GetPosixString());

	return Reader;
}

// ----------------------------------------------------------------
// Function:	Load
// Description:	N/A
// ----------------------------------------------------------------
FUniquePtr<FModuleSong> ASongArchiveLoader::Load(const FPath& SongPath, const FModulePreferences& Preferences, bool bQuiet)
{
	FLogger NopLogger;
	FThreadLogger QuietLogger(FThreadLogger::SUPPRESS_INFO | FThreadLogger::SUPPRESS_WARNING | FThreadLogger::SUPPRESS_ERROR);
	FScopeLogger ScopeLogger(bQuiet ? &QuietLogger : &NopLogger);

	FUniquePtr<FReader> Reader = Open(SongPath);
	return Reader != nullptr ? FModuleSong::Load(*Reader, Preferences) : nullptr;
}
