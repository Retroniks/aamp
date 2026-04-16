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
		{
			Reader.Reset();

			// Check for zip file
			const int Position = SongPath.GetString().FindCaseInsensitive(".zip/");
			if (Position > 0)
			{
				const FString ZipPath = SongPath.GetString().GetSubstring(0, Position + 4);

				if (m_ArchiveReader.Open(ZipPath))
				{
					const FString SongName = SongPath.GetString().GetSubstring(Position + 5);
					Reader = m_ArchiveReader.GetFile(SongName);
				}
			}
		}

		return Reader;
	}

private:
	FArchiveReader m_ArchiveReader;
};
