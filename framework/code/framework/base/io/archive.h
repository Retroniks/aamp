// ----------------------------------------------------------------
// File: archive.h
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#pragma once

#include <framework/base/base.h>
#include <framework/base/types/uniqueptr.h>
#include <framework/base/container/string.h>

class FPath;
class FReader;
struct FFileInfo;

// ----------------------------------------------------------------
// Class:		FArchiveReader
// Description:	N/A
// ----------------------------------------------------------------
class FArchiveReader
{
	F_DELETE_COPY_MOVE_ASSIGN(FArchiveReader);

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
	// Returns true if the file at the index is a directory entry
	bool IsDirectory(int iFile) const;
	// Return metadata for a file by name
	bool GetFileInfo(const FString& Filename, FFileInfo& rInfo) const;
	// Open file by index
	FUniquePtr<FReader> GetFile(int iFile);
	// Open file by name
	FUniquePtr<FReader> GetFile(const FString& Filename);
	// Open archive and file within from a compound path (e.g. "d:/dir/archive.zip/file.ext"), returns null on failure
	FUniquePtr<FReader> OpenFile(const FString& CompoundPath);

private:
	void* m_pArchive = nullptr;
	FString m_Filename;
};

// ----------------------------------------------------------------
// Class:		FArchiveWriter
// Description:	N/A
// ----------------------------------------------------------------
class FArchiveWriter
{
	F_DELETE_COPY_MOVE_ASSIGN(FArchiveWriter);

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
