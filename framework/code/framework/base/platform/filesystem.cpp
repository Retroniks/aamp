// ----------------------------------------------------------------
// File: platform/filesystem.cpp
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#include <stdio.h>
#include <framework/base/container/path.h>
#include <framework/base/platform/fileinfo.h>
#include <framework/base/text/globpattern.h>
#include "filesystem.h"

// ----------------------------------------------------------------
// Class:		LFileCollector
// Description:	Collects walked files into absolute or base-prefixed paths
// ----------------------------------------------------------------
class LFileCollector final : public FFileSystemWalker
{
public:
	LFileCollector(FUniqueArray<FPath>& rFiles)
		: m_rFiles(rFiles)
	{
	}

	virtual void OnWalkFile(const FPath& BasePath, const FPath& FilePath) override
	{
		m_rFiles.Insert(BasePath + FilePath);
	}

private:
	FUniqueArray<FPath>& m_rFiles;
};

// ----------------------------------------------------------------
// Class:		LGlobCollector
// Description:	Collect files that match a base-relative glob
// ----------------------------------------------------------------
class LGlobCollector final : public FFileSystemWalker
{
public:
	LGlobCollector(const FGlobPattern& Pattern, FUniqueArray<FPath>& rFiles)
		: m_Pattern(Pattern)
		, m_rFiles(rFiles)
	{
	}

	virtual void OnWalkFile(const FPath& BasePath, const FPath& FilePath) override
	{
		if (m_Pattern.MatchPath(FilePath))
		{
			m_rFiles.Insert(BasePath + FilePath);
		}
	}

private:
	const FGlobPattern& m_Pattern;
	FUniqueArray<FPath>& m_rFiles;
};

// ----------------------------------------------------------------
// Function:	CollectFiles
// Description:	Collect files matching a wildcard pattern recursively
// ----------------------------------------------------------------
FUniqueArray<FPath> FFileSystem::CollectFiles(const FString& Pattern)
{
	FUniqueArray<FPath> Files;

	const FPath PatternPath = FPath::ConstructAuto(Pattern);
	FPath BasePath = PatternPath.GetDirectories();
	const FPath PatternFilename = PatternPath.GetFilename();

	LFileCollector Collector(Files);
	FFileSystem::Walk(BasePath, PatternFilename, true, Collector);
	return Files;
}

// ----------------------------------------------------------------
// Function:	CollectGlob
// Description:	Collect files matching a path glob
// ----------------------------------------------------------------
FUniqueArray<FPath> FFileSystem::CollectGlob(const FString& Pattern)
{
	FUniqueArray<FPath> Files;
	FPath BasePath;
	FString RelativePattern;

	if (!FGlobPattern::SplitBase(Pattern, BasePath, RelativePattern))
	{
		return Files;
	}

	FGlobPattern GlobPattern;
	GlobPattern.Compile(RelativePattern);

	LGlobCollector Collector(GlobPattern, Files);
	FFileSystem::Walk(BasePath, "*", GlobPattern.RequiresRecursiveWalk(), Collector);
	return Files;
}

// ----------------------------------------------------------------
// Function:	OpenRead
// Description:	N/A
// ----------------------------------------------------------------
FFileHandle FFileSystem::OpenRead(const FString& Filename)
{
	return fopen(Filename.GetPtr(), "rb");
}

// ----------------------------------------------------------------
// Function:	OpenWrite
// Description:	N/A
// ----------------------------------------------------------------
FFileHandle FFileSystem::OpenWrite(const FString& Filename)
{
	return fopen(Filename.GetPtr(), "wb");
}

// ----------------------------------------------------------------
// Function:	Close
// Description:	N/A
// ----------------------------------------------------------------
bool FFileSystem::Close(FFileHandle hFile)
{
	F_ASSERT(hFile != F_FILE_INVALID_HANDLE);
	return fclose(static_cast<FILE*>(hFile)) == 0;
}

// ----------------------------------------------------------------
// Function:	Read
// Description:	N/A
// ----------------------------------------------------------------
fint FFileSystem::Read(FFileHandle hFile, void* pDest, fint nBytes)
{
	F_ASSERT(hFile != F_FILE_INVALID_HANDLE);
	F_ASSERT(nBytes >= 0);
	return fint(fread(pDest, 1, size_t(nBytes), static_cast<FILE*>(hFile)));
}

// ----------------------------------------------------------------
// Function:	Write
// Description:	N/A
// ----------------------------------------------------------------
fint FFileSystem::Write(FFileHandle hFile, const void* pSrc, fint nBytes)
{
	F_ASSERT(hFile != F_FILE_INVALID_HANDLE);
	F_ASSERT(nBytes >= 0);
	return fint(fwrite(pSrc, 1, size_t(nBytes), static_cast<FILE*>(hFile)));
}

// ----------------------------------------------------------------
// Function:	Flush
// Description:	N/A
// ----------------------------------------------------------------
bool FFileSystem::Flush(FFileHandle hFile)
{
	F_ASSERT(hFile != F_FILE_INVALID_HANDLE);
	return fflush(static_cast<FILE*>(hFile)) == 0;
}

// ----------------------------------------------------------------
// Function:	Seek
// Description:	N/A
// ----------------------------------------------------------------
bool FFileSystem::Seek(FFileHandle hFile, FSeekOrigin Origin, fint Offset)
{
	F_ASSERT(hFile != F_FILE_INVALID_HANDLE);

	int NativeOrigin;
	switch (Origin)
	{
		case FSeekOrigin::BEGIN:
			NativeOrigin = SEEK_SET;
			break;
		case FSeekOrigin::END:
			NativeOrigin = SEEK_END;
			break;
		case FSeekOrigin::CURRENT:
			NativeOrigin = SEEK_CUR;
			break;
		default:
			F_BREAKPOINT;
			return false;
	}

#if defined F_COMPILER_CL
	return _fseeki64(static_cast<FILE*>(hFile), Offset, NativeOrigin) == 0;
#else
	return fseek(static_cast<FILE*>(hFile), Offset, NativeOrigin) == 0;
#endif
}

// ----------------------------------------------------------------
// Function:	GetPosition
// Description:	N/A
// ----------------------------------------------------------------
fint FFileSystem::GetPosition(FFileHandle hFile)
{
	F_ASSERT(hFile != F_FILE_INVALID_HANDLE);
#if defined F_COMPILER_CL
	return _ftelli64(static_cast<FILE*>(hFile));
#else
	return ftell(static_cast<FILE*>(hFile));
#endif
}

// ----------------------------------------------------------------
// Function:	GetFileSize
// Description:	N/A
// ----------------------------------------------------------------
fint FFileSystem::GetFileSize(const FString& Filename)
{
	FFileInfo Info;
	return GetFileInfo(Filename, Info) && Info.IsFile() ? Info.m_Size : -1;
}

// ----------------------------------------------------------------
// Function:	FileExists
// Description:	N/A
// ----------------------------------------------------------------
bool FFileSystem::FileExists(const FString& File)
{
	FFileInfo Info;
	return GetFileInfo(File, Info) && Info.IsFile();
}

// ----------------------------------------------------------------
// Function:	DirectoryExists
// Description:	N/A
// ----------------------------------------------------------------
bool FFileSystem::DirectoryExists(const FString& Path)
{
	FFileInfo Info;
	return GetFileInfo(Path, Info) && Info.IsDirectory();
}

// ----------------------------------------------------------------
// Function:	DeleteFile
// Description:	N/A
// ----------------------------------------------------------------
bool FFileSystem::DeleteFile(const FString& File)
{
	return remove(File.GetPtr()) == 0;
}

// ----------------------------------------------------------------
// Function:	CreateDirectories
// Description:	N/A
// ----------------------------------------------------------------
bool FFileSystem::CreateDirectories(const FPath& Directory)
{
	if (Directory.IsEmpty())
		return true;

	F_ASSERT(Directory.IsDirectoryPath());

	if (DirectoryExists(Directory))
		return true;

	const FString& Path = Directory.GetPosixString();
	int iRootEnd = 0;
	if (Path.GetLength() >= 3 && Path[1] == ':' && Path[2] == '/')
	{
		iRootEnd = 3;
	}
	else if (Directory.IsNetworkPath())
	{
		const int iServerEnd = Path.Find('/', 2);
		if (iServerEnd == F_STRING_INVALID_POSITION)
			return false;

		const int iShareEnd = Path.Find('/', iServerEnd + 1);
		if (iShareEnd == F_STRING_INVALID_POSITION)
			return false;

		iRootEnd = iShareEnd + 1;
	}
	else if (Path[0] == '/')
	{
		iRootEnd = 1;
	}

	int iPosition = -1;
	while ((iPosition = Path.Find('/', iPosition + 1)) != F_STRING_INVALID_POSITION)
	{
		if (iPosition < iRootEnd)
			continue;

		const FString Parent = Path.GetSubstring(0, iPosition);
		if (!DirectoryExists(Parent) && !CreateDirectory(Parent))
			return false;
	}

	return DirectoryExists(Directory);
}
