// ----------------------------------------------------------------
// File: archive.h
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#pragma once

#include <framework/base/base.h>
#include <framework/base/types/uniqueptr.h>

class FPath;
class FString;
class FReader;

// ----------------------------------------------------------------
// Class:		FArchiveReader
// Description: N/A
// ----------------------------------------------------------------
class FArchiveReader
{
	F_DISALLOW_COPY_AND_ASSIGN(FArchiveReader);

public:
	FArchiveReader();
	~FArchiveReader();

	// Open archive
	bool Open(const FString& Filename);
	// Close archive
	void Close();

	// Returns the number of files in this archive
	int GetNumFiles() const;
	// Returns the filename at the
	FPath GetFilename(int iFile) const;
	// Returns a reader
	FUniquePtr<FReader> GetFile(int iFile);
	// Open file
	FUniquePtr<FReader> GetFile(const FString& Filename);

private:
	struct mz_zip_archive_tag* m_pArchive;
};
