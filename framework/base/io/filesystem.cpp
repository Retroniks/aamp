// ----------------------------------------------------------------
// File: filesystem.cpp
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#include <io.h>			// For access().
#include <sys/types.h>	// For stat().
#include <sys/stat.h>	// For stat().
#include <stdio.h>
#include <framework/base/adt/path.h>
#include "filesystem.h"
#include "file.h"

#ifdef F_COMPILER_CL
#	define access _access
#	define stat _stat
#endif

// ----------------------------------------------------------------
// Function:	FileOpen
// Description: N/A
// ----------------------------------------------------------------
FFileHandle FFileSystem::FileOpen(const FString& Filename, LFileOpenMode Mode)
{
	const char* pMode = nullptr;
	switch (Mode)
	{
	case FILE_OPEN_READ:
		pMode = "rb";
		break;
	case FILE_OPEN_WRITE:
		pMode = "wb";
		break;
	default:
		F_BREAKPOINT;
	}

	return fopen(Filename.GetPtr(), pMode);
}

// ----------------------------------------------------------------
// Function:	FileClose
// Description: N/A
// ----------------------------------------------------------------
bool FFileSystem::FileClose(FFileHandle hFile)
{
	return fclose((FILE*)hFile) == 0;
}

// ----------------------------------------------------------------
// Function:	FileRead
// Description: N/A
// ----------------------------------------------------------------
fint FFileSystem::FileRead(FFileHandle hFile, void* pDest, fint nBytes)
{
	return fread(pDest, 1, (size_t)nBytes, (FILE*)hFile);
}

// ----------------------------------------------------------------
// Function:	FileWrite
// Description: N/A
// ----------------------------------------------------------------
fint FFileSystem::FileWrite(FFileHandle hFile, const void* pSrc, fint nBytes)
{
	return fwrite(pSrc, 1, (size_t)nBytes, (FILE*)hFile);
}

// ----------------------------------------------------------------
// Function:	FileFlush
// Description: N/A
// ----------------------------------------------------------------
void FFileSystem::FileFlush(FFileHandle hFile)
{
	fflush((FILE*)hFile);
}

// ----------------------------------------------------------------
// Function:	FileSeekBegin
// Description: N/A
// ----------------------------------------------------------------
bool FFileSystem::FileSeekBegin(FFileHandle hFile, fint Offset)
{
	// _FILE_OFFSET_BITS=64 on linux
	return _fseeki64((FILE*)hFile, Offset, SEEK_SET) == 0;
}

// ----------------------------------------------------------------
// Function:	FileSeekEnd
// Description: N/A
// ----------------------------------------------------------------
bool FFileSystem::FileSeekEnd(FFileHandle hFile, fint Offset)
{
	return _fseeki64((FILE*)hFile, Offset, SEEK_END) == 0;
}

// ----------------------------------------------------------------
// Function:	FileSeekCurrent
// Description: N/A
// ----------------------------------------------------------------
bool FFileSystem::FileSeekCurrent(FFileHandle hFile, fint Offset)
{
	return _fseeki64((FILE*)hFile, Offset, SEEK_CUR) == 0;
}

// ----------------------------------------------------------------
// Function:	FilePosition
// Description: N/A
// ----------------------------------------------------------------
fint FFileSystem::FilePosition(FFileHandle hFile)
{
	return _ftelli64((FILE*)hFile);
}

// ----------------------------------------------------------------
// Function:	FileExist
// Description: N/A
// ----------------------------------------------------------------
bool FFileSystem::FileExist(const FString& Filename)
{
	FFileReader FileReader;
	return FileReader.Open(Filename);
}

// ----------------------------------------------------------------
// Function:	DirectoryExists
// Description: N/A
// ----------------------------------------------------------------
bool FFileSystem::DirectoryExists(const FString& Path)
{
	if (access(Path.GetPtr(), 0) == 0)
	{
		struct stat status;
		stat(Path.GetPtr(), &status);
		return (status.st_mode & S_IFDIR) != 0;
	}

	return false;
}

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

// ----------------------------------------------------------------
// Function:	OnTraverseFile
// Description: N/A
// ----------------------------------------------------------------
void FFileCollectTraverse::OnTraverseFile(const FPath& ParentDirectory, const char* pName)
{
	if (m_bAbsolutePath)
	{
		FPath Path = ParentDirectory;
		Path += FPath::FilenameConstruct(pName);
		m_Files.PushBack(Path);
	}
	else
		m_Files.PushBack(pName);
}

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

// ----------------------------------------------------------------
// Function:	Traverse
// Description: N/A
// ----------------------------------------------------------------
void FFileTouchTraverse::Traverse(const class FPath& Path, bool bRecursive)
{
	FFileTouchTraverse Toucher;
	FFileSystem::Traverse(Path, bRecursive, &Toucher);
}

// ----------------------------------------------------------------
// Function:	OnTraverseFile
// Description: N/A
// ----------------------------------------------------------------
void FFileTouchTraverse::OnTraverseFile(const FPath& ParentDirectory, const char* pName)
{
	FPath Filename = ParentDirectory;
	Filename += FPath::FilenameConstruct(pName);

	FFileSystem::Touch(Filename);
}
