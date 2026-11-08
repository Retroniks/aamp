// ----------------------------------------------------------------
// File: archiveutil.h
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#pragma once

#include <framework/base/container/path.h>
#include <framework/base/container/uniquearray.h>

// ----------------------------------------------------------------
// Class:		FArchiveUtil
// Description:	Utility functions for paths into zip archives
// ----------------------------------------------------------------
class FArchiveUtil
{
public:
	// Collect files matching a path glob, including files inside zip archives as compound paths (e.g. "dir/archive.zip/file.ext")
	static FUniqueArray<FPath> CollectGlob(const FString& Pattern, bool bCaseSensitive = true);
};
