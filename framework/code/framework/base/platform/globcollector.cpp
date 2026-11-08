// ----------------------------------------------------------------
// File: globcollector.cpp
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#include <framework/base/text/globpattern.h>
#include "globcollector.h"

// ----------------------------------------------------------------
// Function:	OnWalkFile
// Description:	N/A
// ----------------------------------------------------------------
void FGlobCollector::OnWalkFile(const FPath& BasePath, const FPath& FilePath)
{
	if (m_Pattern.MatchPath(FilePath))
		m_rFiles.Insert(BasePath + FilePath);
}
