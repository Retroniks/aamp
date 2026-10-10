// ----------------------------------------------------------------
// File: globpattern.h
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#pragma once

#include <framework/base/container/array.h>
#include <framework/base/container/path.h>

// ----------------------------------------------------------------
// Class:		FGlobPattern
// Description:	Compiled path glob pattern
// ----------------------------------------------------------------
class FGlobPattern
{
public:
	// Compile a path glob pattern
	bool Compile(const FString& Pattern);
	// Compile a path glob pattern that ignores case
	bool CompileCaseInsensitive(const FString& Pattern);
	// Match a base-relative path against the compiled glob pattern
	bool MatchPath(const FPath& Path) const;
	// Returns true if matching can reference nested paths
	bool RequiresRecursiveWalk() const { return m_bRecursive; }

	// Return true if the string contains glob wildcard syntax
	static bool HasWildcards(const FString& Pattern);
	// Split a glob into a fixed base directory and base-relative pattern
	static bool SplitBase(const FString& Pattern, FPath& rBasePath, FString& rRelativePattern);

private:
	bool CompilePattern(const FString& Pattern, bool bCaseSensitive);

private:
	FArray<FString> m_Segments;
	bool m_bRecursive = false;
	bool m_bCaseSensitive = true;
};
