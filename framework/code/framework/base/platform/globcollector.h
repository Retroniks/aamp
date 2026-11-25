// ----------------------------------------------------------------
// File: globcollector.h
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#pragma once

#include <framework/base/container/path.h>
#include <framework/base/container/uniquearray.h>
#include "filesystem.h"

class FGlobPattern;

// ----------------------------------------------------------------
// Class:		FGlobCollector
// Description:	Collect the walked files that match a glob
// ----------------------------------------------------------------
class FGlobCollector : public FFileSystemWalker
{
public:
	FGlobCollector(const FGlobPattern& Pattern, FUniqueArray<FPath>& rFiles) : m_Pattern(Pattern), m_rFiles(rFiles) { }
	~FGlobCollector() = default;

	// Insert the file if the path relative to the base matches the glob
	virtual void OnWalkFile(const FPath& BasePath, const FPath& FilePath) override;

	// Returns the glob the files are matched against
	const FGlobPattern& GetPattern() const { return m_Pattern; }
	// Returns the collected files
	FUniqueArray<FPath>& GetFiles() const { return m_rFiles; }

private:
	const FGlobPattern& m_Pattern;
	FUniqueArray<FPath>& m_rFiles;
};
