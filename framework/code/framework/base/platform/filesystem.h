// ----------------------------------------------------------------
// File: platform/filesystem.h
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#pragma once

#include <framework/base/container/path.h>
#include <framework/base/types/seekorigin.h>

struct FFileInfo;

using FFileHandle = void*;
inline constexpr FFileHandle F_FILE_INVALID_HANDLE = nullptr;

// ----------------------------------------------------------------
// Class:		FFileSystem
// Description:	Low-level file system functions
// ----------------------------------------------------------------
class FFileSystem
{
public:
	enum class LTime
	{
		CREATED,
		MODIFIED
	};

	// Walk all files in a directory and optionally its subdirectories
	static bool Walk(const FPath& Path, const FString& Pattern, bool bRecursive, class FFileSystemWalker& rWalker);

	// Open a file for reading
	static FFileHandle OpenRead(const FString& Filename);
	// Open a file for writing and truncate its contents
	static FFileHandle OpenWrite(const FString& Filename);
	// Close an opened file
	static bool Close(FFileHandle hFile);
	// Read from file and returns the number bytes read
	static fint Read(FFileHandle hFile, void* pDest, fint nBytes);
	// Write to file and returns the number bytes written
	static fint Write(FFileHandle hFile, const void* pSrc, fint nBytes);
	// Flush all buffers
	static bool Flush(FFileHandle hFile);
	// Seek relative to an origin
	static bool Seek(FFileHandle hFile, FSeekOrigin Origin, fint Offset);
	// Returns the current position of the file cursor
	static fint GetPosition(FFileHandle hFile);

	// Returns the size of a file in bytes
	static fint GetFileSize(const FString& Filename);
	// Return file metadata in one platform query
	static bool GetFileInfo(const FString& Filename, FFileInfo& rInfo);
	// Checks if a file exists
	static bool FileExists(const FString& File);
	// Update timestamp of specified file
	static bool TouchFile(const FString& File, bool bAllowCreate);
	// Copy a file
	static bool CopyFile(const FString& SourceFile, const FString& DestinationFile);
	// Delete a file
	static bool DeleteFile(const FString& File);
	// Rename a file. If the new file already exists it will be overwritten
	static bool RenameFile(const FString& OldFile, const FString& NewFile);
	// Returns the file time
	static uint64 GetFileTime(const FString& File, LTime);
	// Returns the file time as a string
	static FString GetLocalFileTime(const FString& File, LTime);

	// Check if a directory exists
	static bool DirectoryExists(const FString& Path);
	// Create a new directory
	static bool CreateDirectory(const FString& Directory);
	// Create a directory and any missing parent directories
	static bool CreateDirectories(const FPath& Directory);
	// Delete a directory
	static bool DeleteDirectory(const FString& Directory);
	// Set current working directory
	static bool SetCurrentDirectory(const FString& Path);
	// Returns the current working directory
	static FPath GetCurrentDirectory();

	// Enumerate drives (C: etc on Windows)
	static FArray<FPath> EnumerateDrives();
};

// ----------------------------------------------------------------
// Class:		FFileSystemWalker
// Description:	N/A
// ----------------------------------------------------------------
class FFileSystemWalker
{
public:
	virtual ~FFileSystemWalker() { }
	// Called for each file	in the walk
	virtual void OnWalkFile(const FPath& /*BasePath*/, const FPath& /*FilePath*/) { }
	// Called when stepping in to a directory
	virtual void OnEnterDirectory(const FPath& /*BasePath*/, const FPath& /*DirectoryPath*/) { }
	// Called when stepping out of a directory
	virtual void OnLeaveDirectory(const FPath& /*BasePath*/, const FPath& /*DirectoryPath*/) { }
};

// ----------------------------------------------------------------
// Class:		FFileCollector
// Description:	N/A
// ----------------------------------------------------------------
class FFileCollector : public FFileSystemWalker
{
public:
	FFileCollector(int ReserveNumFiles = 256) : m_bIncludeBasePath(false) { m_Files.Reserve(ReserveNumFiles); }

	// Clear files
	void Clear() { m_Files.Clear(); }
	// Collect files
	bool CollectFiles(const FPath& Path, const FString& Pattern, bool bRecursive, bool bIncludeBasePath);

	// Returns the number of files collected
	int GetNumFiles() const { return m_Files.GetNum(); }
	// Returns a collected file by index
	const FPath& GetFile(int iFile) const { return m_Files[iFile]; }
	// Returns all files
	const FArray<FPath>& GetFiles() const { return m_Files; }

protected:
	virtual void OnWalkFile(const FPath& BasePath, const FPath& FilePath) override;

	FArray<FPath> m_Files;
	bool m_bIncludeBasePath;
};
