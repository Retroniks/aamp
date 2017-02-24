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
	// Open file by index
	FUniquePtr<FReader> GetFile(int iFile);
	// Open file by name
	FUniquePtr<FReader> GetFile(const FString& Filename);

private:
	void* m_pArchive = nullptr;
};

// ----------------------------------------------------------------
// Class:		FArchiveWriter
// Description: N/A
// ----------------------------------------------------------------
class FArchiveWriter
{
	F_DISALLOW_COPY_AND_ASSIGN(FArchiveWriter);

public:
	FArchiveWriter();
	~FArchiveWriter();

	// Open archive
	bool Open(const FString& Filename);
	// Close archive
	void Close();

	// Add file to archive
	bool AddFile(const FString& Filename, const FString& DiskFilename, uint CompressionLevel = 6);
	// Add file to archive
	bool AddFile(const FString& Filename, const void* pContents, fint Size, uint CompressionLevel = 6);

private:
	void* m_pArchive = nullptr;
};
