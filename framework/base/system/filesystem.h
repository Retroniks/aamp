// ----------------------------------------------------------------
// File: filesystem.h
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#pragma once

#include <framework/base/container/path.h>

typedef void* FFileHandle;
const FFileHandle F_FILE_INVALID_HANDLE = nullptr;

// ----------------------------------------------------------------
// Class:		FFileSystem
// Description: N/A
// ----------------------------------------------------------------
class FFileSystem
{
public:
	enum class LOpenMode
	{
		READ,		// Open file for read
		WRITE,		// Open file for write
	};

	enum class LTime
	{
		CREATED,
		MODIFIED
	};

	// Walk all files in a directory and subdirectories
	static bool Walk(const class FPath&, bool bRecursive, class FFileSystemWalker*);

	// Open a file for read/write
	static FFileHandle FileOpen(const FString& Filename, LOpenMode Mode);
	// Close an opened file
	static bool FileClose(FFileHandle hFile);
	// Read from file and returns the number bytes read
	static fint FileRead(FFileHandle hFile, void* pDest, fint nBytes);
	// Write to file and returns the number bytes written
	static fint FileWrite(FFileHandle hFile, const void* pSrc, fint nBytes);
	// Flush all buffers
	static void FileFlush(FFileHandle hFile);
	// Seek relative to first byte in file
	static bool FileSeekBegin(FFileHandle hFile, fint Offset);
	// Seek relative to last byte in file
	static bool FileSeekEnd(FFileHandle hFile, fint Offset);
	// Seek relative to current position
	static bool FileSeekCurrent(FFileHandle hFile, fint Offset);
	// Returns the current position of the file cursor
	static fint FilePosition(FFileHandle hFile);

	// Returns the size of a file in bytes
	static fint FileSize(const FString& Filename);
	// Checks if a file exists
	static bool FileExist(const FString& File);
	// Update timestamp of specified file
	static void FileTouch(const FString& File, bool bAllowCreate);
	// Copy a file
	static bool FileCopy(const FString& SourceFile, const FString& DestinationFile);
	// Delete a file
	static bool FileDelete(const FString& File);
	// Rename a file. If the new file already exists it will be overwritten
	static bool FileRename(const FString& OldFile, const FString& NewFile);
	// Returns the file time
	static uint64 FileTime(const FString& File, LTime);
	// Returns the file time as a string
	static FString FileTimeLocal(const FString& File, LTime);

	// Check if a directory exists
	static bool DirectoryExists(const FString& Path);
	// Create a new directory
	static bool DirectoryCreate(const FString& Directory);
	// Delete a directory
	static bool DirectoryDelete(const FString& Directory);
	// Set current working directory
	static void DirectoryChange(const FString& Path);
	// Returns the current working directory
	static FString DirectoryGetCurrent();

	// Enumerate drives (C: etc on Windows)
	static FArray<FString> EnumerateDrives();
};

// ----------------------------------------------------------------
// Class:		FFileSystemWalker
// Description: N/A
// ----------------------------------------------------------------
class FFileSystemWalker
{
public:
	virtual ~FFileSystemWalker() { }
	// Called for each file	in the walk
	virtual void OnWalkFile(const FPath& ParentDirectory, const FPath& Name) { }
	// Called when stepping in to a directory
	virtual void OnEnterDirectory(const FPath& ParentDirectory, const FPath& Name) { }
	// Called when stepping out of a directory
	virtual void OnLeaveDirectory(const FPath& ParentDirectory, const FPath& Name) { }
};

// ----------------------------------------------------------------
// Class:		FFileCollectWalker
// Description: N/A
// ----------------------------------------------------------------
class FFileCollectWalker : public FFileSystemWalker
{
public:
	FFileCollectWalker(bool bCollectWithPath, int ReserveNumFiles = 256) : m_bCollectWithPath(bCollectWithPath) { m_Files.Reserve(ReserveNumFiles); }

	void OnWalkFile(const FPath& ParentDirectory, const FPath& Name) override;

	// Returns the number of files collected
	int GetNum() const { return m_Files.GetNum(); }
	// Returns a collected file by index
	const FPath& GetFile(int iFile) const { return m_Files[iFile]; }
	// Returns all files
	const FArray<FPath>& GetFiles() const { return m_Files; }

private:
	FArray<FPath> m_Files;
	bool m_bCollectWithPath;
};

// ----------------------------------------------------------------
// Class:		FFileTouchWalker
// Description: N/A
// ----------------------------------------------------------------
class FFileTouchWalker : public FFileSystemWalker
{
public:
	static void Walk(const class FPath&, bool bRecursive);

	void OnWalkFile(const FPath& ParentDirectory, const FPath& Name) override;
};
