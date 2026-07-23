// ----------------------------------------------------------------
// File: songreaderutil.h
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#pragma once

#include <framework/base/io/filestream.h>
#include <framework/base/io/archive.h>
#include <framework/base/types/uniqueptr.h>
#include <framework/base/container/path.h>

// ----------------------------------------------------------------
// Class:		ASongReaderUtil
// Description:	N/A
// ----------------------------------------------------------------
class ASongReaderUtil
{
public:
	FUniquePtr<FReader> Open(const FPath& SongPath)
	{
		FUniquePtr<FReader> Reader(new FBlockFileReader(SongPath));

		if (!Reader->IsReady())
			Reader = m_ArchiveReader.OpenFile(SongPath.GetPosixString());

		return Reader;
	}

private:
	FArchiveReader m_ArchiveReader;
};
