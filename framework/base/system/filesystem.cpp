// ----------------------------------------------------------------
// File: filesystem.cpp
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#include <stdio.h>
#include <framework/base/container/path.h>
#include "filesystem.h"

// ----------------------------------------------------------------
// Function:	FileOpen
// Description: N/A
// ----------------------------------------------------------------
FFileHandle FFileSystem::FileOpen(const FString& Filename, LOpenMode Mode)
{
	const char* pMode = nullptr;
	switch (Mode)
	{
	case LOpenMode::READ:
		pMode = "rb";
		break;
	case LOpenMode::WRITE:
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
#if defined F_COMPILER_CL
	return _fseeki64((FILE*)hFile, Offset, SEEK_SET) == 0;
#else
	return fseek((FILE*)hFile, Offset, SEEK_SET) == 0;
#endif
}

// ----------------------------------------------------------------
// Function:	FileSeekEnd
// Description: N/A
// ----------------------------------------------------------------
bool FFileSystem::FileSeekEnd(FFileHandle hFile, fint Offset)
{
#if defined F_COMPILER_CL
	return _fseeki64((FILE*)hFile, Offset, SEEK_END) == 0;
#else
	return fseek((FILE*)hFile, Offset, SEEK_END) == 0;
#endif
}

// ----------------------------------------------------------------
// Function:	FileSeekCurrent
// Description: N/A
// ----------------------------------------------------------------
bool FFileSystem::FileSeekCurrent(FFileHandle hFile, fint Offset)
{
#if defined F_COMPILER_CL
	return _fseeki64((FILE*)hFile, Offset, SEEK_CUR) == 0;
#else
	return fseek((FILE*)hFile, Offset, SEEK_CUR) == 0;
#endif
}

// ----------------------------------------------------------------
// Function:	FilePosition
// Description: N/A
// ----------------------------------------------------------------
fint FFileSystem::FilePosition(FFileHandle hFile)
{
#if defined F_COMPILER_CL
	return _ftelli64((FILE*)hFile);
#else
	return ftell((FILE*)hFile);
#endif
}

// ----------------------------------------------------------------
// Function:	FileSize
// Description: N/A
// ----------------------------------------------------------------
fint FFileSystem::FileSize(const FString& Filename)
{
	auto hFile = FileOpen(Filename, LOpenMode::READ);
	if (hFile)
	{
		FileSeekEnd(hFile, 0);
		const fint Size = FilePosition(hFile);
		FileClose(hFile);
		return Size;
	}

	return -1;
}

// ----------------------------------------------------------------
// Function:	FileExist
// Description: N/A
// ----------------------------------------------------------------
bool FFileSystem::FileExist(const FString& File)
{
	const FFileHandle hFile = FileOpen(File, LOpenMode::READ);
	if (hFile == F_FILE_INVALID_HANDLE)
		return false;

	FileClose(hFile);
	return true;
}

// ----------------------------------------------------------------
// Function:	FileDelete
// Description: N/A
// ----------------------------------------------------------------
bool FFileSystem::FileDelete(const FString& File)
{
	return remove(File.GetPtr()) == 0;
}

// ----------------------------------------------------------------
// Function:	FileRename
// Description: N/A
// ----------------------------------------------------------------
bool FFileSystem::FileRename(const FString& OldFile, const FString& NewFile)
{
	FileDelete(NewFile);
	return rename(OldFile.GetPtr(), NewFile.GetPtr()) == 0;
}

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

// ----------------------------------------------------------------
// Function:	OnWalkFile
// Description: N/A
// ----------------------------------------------------------------
void FFileCollectWalker::OnWalkFile(const FPath& ParentDirectory, const FPath& Name)
{
	if (m_bCollectWithPath)
	{
		FPath Path = ParentDirectory;
		Path += Name;
		m_Files.PushBack(Path);
	}
	else
		m_Files.PushBack(Name);
}

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

// ----------------------------------------------------------------
// Function:	Walk
// Description: N/A
// ----------------------------------------------------------------
void FFileTouchWalker::Walk(const class FPath& Path, bool bRecursive)
{
	FFileTouchWalker Toucher;
	FFileSystem::Walk(Path, bRecursive, &Toucher);
}

// ----------------------------------------------------------------
// Function:	OnWalkFile
// Description: N/A
// ----------------------------------------------------------------
void FFileTouchWalker::OnWalkFile(const FPath& ParentDirectory, const FPath& Name)
{
	FPath Filename = ParentDirectory;
	Filename += Name;

	FFileSystem::FileTouch(Filename, false);
}
