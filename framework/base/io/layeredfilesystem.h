// ----------------------------------------------------------------
// File: layeredfilesystem.h
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#pragma once

#include <framework/base/container/path.h>
#include <framework/base/container/uniquearray.h>
#include "archive.h"

// ----------------------------------------------------------------
// Class:		FLayeredFileSystem
// Description:	High-level file system functions with support for
//				multiple search paths and Zip archives
// ----------------------------------------------------------------
class FLayeredFileSystem
{
	struct LSearchEntry
	{
		FUniquePtr<FArchiveReader> m_Archive;
		FPath m_Path;
	};

public:
	FLayeredFileSystem();
	~FLayeredFileSystem() = default;

	// Add search path
	bool AddPath(const FPath& Path);
	// Add archive
	bool AddArchive(const FString& Filename);

	// Open file for reading
	FUniquePtr<FReader> Open(const FString& Filename);
	// Collect all files matching the specified pattern
	FUniqueArray<FString> Collect(const FString& Pattern);

private:
	FArray<LSearchEntry> m_SearchEntries;
};

// Global instance
extern FLayeredFileSystem g_LayeredFileSystem;
