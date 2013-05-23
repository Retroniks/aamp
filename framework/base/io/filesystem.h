// ----------------------------------------------------------------
// File: filesystem.h
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#pragma once

#include <framework/base/adt/string.h>

class FPath;

typedef void* FFileHandle;
const FFileHandle F_FILE_INVALID_HANDLE = nullptr;

// ----------------------------------------------------------------
// Class:		FFileSystem
// Description: N/A
// ----------------------------------------------------------------
class FFileSystem
{
public:
	enum LFileOpenMode
	{
		FILE_OPEN_READ,		// FileOpen file for read
		FILE_OPEN_WRITE,	// FileOpen file for write
	};

	// Open a file for read/write
	static FFileHandle FileOpen(const FString& Filename, LFileOpenMode Mode);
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

	// Traverse all files in a directory and subdirectories
	static bool Traverse(const class FPath&, bool bRecursive, class FTraverseCallback*);

	// Update timestamp of specified file
	static void Touch(const FString& Filename);
	// Copy a file
	static bool CopyFile(const FString& SourceFile, const FString& DestFile);
	// Checks if a file exists
	static bool FileExist(const FString& Filename);
	// Checks if a directory exists
	static bool DirectoryExists(const FString& Path);
	// Creates a new directory
	static bool DirectoryCreate(const FString& Directory);
	// Set current working directory
	static void DirectoryChange(const FString& Path);
	// Returns the current working directory
	static FString GetCurrentDirectory();
};

// ----------------------------------------------------------------
// Class:		FTraverseCallback
// Description: N/A
// ----------------------------------------------------------------
class FTraverseCallback
{
public:
	virtual ~FTraverseCallback() { }
	// Called for each traversed file
	virtual void OnTraverseFile(const FPath& ParentDirectory, const char* pName) { }
	// Called for each traversed directory
	virtual void OnTraverseDirectory(const FPath& ParentDirectory, const char* pName) { }
	// Called when stepping out of a directory
	virtual void OnLeaveDirectory() { }
};

// ----------------------------------------------------------------
// Class:		FFileCollectTraverse
// Description: N/A
// ----------------------------------------------------------------
class FFileCollectTraverse : public FTraverseCallback
{
public:
	FFileCollectTraverse(bool bAbsolutePath, int ReserveNumFiles = 256) : m_bAbsolutePath(bAbsolutePath) { m_Files.Reserve(ReserveNumFiles); }

	void OnTraverseFile(const FPath& ParentDirectory, const char* pName);

	FArray<FString> m_Files;

private:
	bool m_bAbsolutePath;
};

// ----------------------------------------------------------------
// Class:		FFileTouchTraverse
// Description: N/A
// ----------------------------------------------------------------
class FFileTouchTraverse : public FTraverseCallback
{
public:
	static void Traverse(const class FPath&, bool bRecursive);

	void OnTraverseFile(const FPath& ParentDirectory, const char* pName);
};
