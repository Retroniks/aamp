// ----------------------------------------------------------------
// File: globpattern.cpp
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#include <framework/base/container/stringtools.h>
#include "globpattern.h"

// ----------------------------------------------------------------
// Function:	FindFirstGlobWildcard
// Description:	Return first wildcard position in a glob pattern
// ----------------------------------------------------------------
static int FindFirstGlobWildcard(const FString& Pattern)
{
	const int iStar = Pattern.Find('*');
	const int iQuestion = Pattern.Find('?');

	if (iStar == F_STRING_INVALID_POSITION)
	{
		return iQuestion;
	}
	if (iQuestion == F_STRING_INVALID_POSITION)
	{
		return iStar;
	}

	return FMin(iStar, iQuestion);
}

// ----------------------------------------------------------------
// Function:	MatchGlobSegments
// Description:	Match path segments. ** is the only segment that crosses directories
// ----------------------------------------------------------------
static bool MatchGlobSegments(const FArray<FString>& PatternSegments, int iPattern, const FArray<FString>& PathSegments, int iPath, bool bCaseSensitive)
{
	if (iPattern == PatternSegments.GetNum())
	{
		return iPath == PathSegments.GetNum();
	}

	const FString& Segment = PatternSegments[iPattern];
	if (Segment == "**")
	{
		if (MatchGlobSegments(PatternSegments, iPattern + 1, PathSegments, iPath, bCaseSensitive))
			return true;

		return iPath < PathSegments.GetNum() && MatchGlobSegments(PatternSegments, iPattern, PathSegments, iPath + 1, bCaseSensitive);
	}

	if (iPath == PathSegments.GetNum())
		return false;

	const char* pPathSegment = PathSegments[iPath].GetPtr();
	const bool bMatch = bCaseSensitive ? FStringTools::MatchWildcards(pPathSegment, Segment.GetPtr()) : FStringTools::MatchWildcardsCaseInsensitive(pPathSegment, Segment.GetPtr());

	return bMatch && MatchGlobSegments(PatternSegments, iPattern + 1, PathSegments, iPath + 1, bCaseSensitive);
}

// ----------------------------------------------------------------
// Function:	Compile
// Description:	Compile a path glob pattern
// ----------------------------------------------------------------
bool FGlobPattern::Compile(const FString& Pattern)
{
	return CompilePattern(Pattern, true);
}

// ----------------------------------------------------------------
// Function:	CompileCaseInsensitive
// Description:	Compile a path glob pattern that ignores case
// ----------------------------------------------------------------
bool FGlobPattern::CompileCaseInsensitive(const FString& Pattern)
{
	return CompilePattern(Pattern, false);
}

// ----------------------------------------------------------------
// Function:	MatchPath
// Description:	Match a base-relative path against the compiled glob pattern
// ----------------------------------------------------------------
bool FGlobPattern::MatchPath(const FPath& Path) const
{
	FArray<FString> PathSegments;
	Path.GetPosixString().Split(PathSegments, '/');

	return MatchGlobSegments(m_Segments, 0, PathSegments, 0, m_bCaseSensitive);
}

// ----------------------------------------------------------------
// Function:	HasWildcards
// Description:	Return true if the string contains glob wildcard syntax
// ----------------------------------------------------------------
bool FGlobPattern::HasWildcards(const FString& Pattern)
{
	return FindFirstGlobWildcard(Pattern) != F_STRING_INVALID_POSITION;
}

// ----------------------------------------------------------------
// Function:	SplitBase
// Description:	Split a glob into a fixed base directory and base-relative pattern
// ----------------------------------------------------------------
bool FGlobPattern::SplitBase(const FString& Pattern, FPath& rBasePath, FString& rRelativePattern)
{
	const FPath NormalizedPattern = FPath::ConstructNormalizedAuto(Pattern);
	const FString& PatternString = NormalizedPattern.GetPosixString();
	const int iWildcard = FindFirstGlobWildcard(PatternString);

	if (iWildcard == F_STRING_INVALID_POSITION)
	{
		rBasePath = NormalizedPattern.GetDirectories();
		rRelativePattern = NormalizedPattern.GetFilename().GetPosixString();
		return rBasePath.IsDirectoryPath();
	}

	const int iBaseEnd = PatternString.FindReverse('/', iWildcard);
	if (iBaseEnd == F_STRING_INVALID_POSITION)
	{
		rBasePath = FPath::ConstructDirectory("");
		rRelativePattern = PatternString;
	}
	else
	{
		rBasePath = FPath::ConstructDirectory(PatternString.GetSubstring(0, iBaseEnd + 1));
		rRelativePattern = PatternString.GetSubstring(iBaseEnd + 1);
	}

	return rBasePath.IsDirectoryPath();
}

// ----------------------------------------------------------------
// Function:	CompilePattern
// Description:	N/A
// ----------------------------------------------------------------
bool FGlobPattern::CompilePattern(const FString& Pattern, bool bCaseSensitive)
{
	m_Segments.Clear();
	m_bRecursive = false;
	m_bCaseSensitive = bCaseSensitive;

	FArray<FString> RawSegments;
	Pattern.Split(RawSegments, '/');

	for (const FString& Segment : RawSegments)
	{
		if (Segment.GetLength() > 2 && Segment[0] == '*' && Segment[1] == '*')
		{
			m_Segments.PushBack("**");
			m_Segments.PushBack(FString("*") + Segment.GetSubstring(2));
			m_bRecursive = true;
		}
		else
		{
			m_Segments.PushBack(Segment);
			if (Segment == "**")
			{
				m_bRecursive = true;
			}
		}
	}

	if (Pattern.Find('/') != F_STRING_INVALID_POSITION)
	{
		m_bRecursive = true;
	}

	return true;
}
