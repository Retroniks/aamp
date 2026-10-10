// ----------------------------------------------------------------
// File: songreaderutil.h
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#pragma once

#include <framework/base/io/stream.h>
#include <framework/base/io/archive.h>
#include <framework/base/types/uniqueptr.h>
#include <framework/base/container/path.h>

class FFileSystemWalker;

// ----------------------------------------------------------------
// Class:		ASongReaderUtil
// Description:	N/A
// ----------------------------------------------------------------
class ASongReaderUtil
{
public:
	// Open a song from disk file system or ZIP archives
	FUniquePtr<FReader> Open(const FPath& SongPath);

	// Walk the files that match a case insensitive path glob. Zip archives are walked like directories by recursive globs
	static bool WalkGlob(const FString& Pattern, FFileSystemWalker& rWalker);

private:
	FArchiveReader m_ArchiveReader;
};
