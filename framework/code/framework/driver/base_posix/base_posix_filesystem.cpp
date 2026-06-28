// ----------------------------------------------------------------
// File: base_posix_filesystem.cpp
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#if defined F_PLATFORM_NIX

#include <glob.h>
#include <fcntl.h>
#include <utime.h>
#include <errno.h>
#include <unistd.h>
#include <dirent.h>
#include <sys/stat.h>
#include <cstdio>
#include <ctime>
#include <framework/base/platform/fileinfo.h>
#include <framework/base/platform/filesystem.h>
#include <framework/base/container/path.h>
#include <framework/base/hash/hash.h>

// ----------------------------------------------------------------
// Function:	Walk
// Description:	N/A
// ----------------------------------------------------------------
bool FFileSystem::Walk(const FPath& BasePath, const FString& Pattern, bool bRecursive, FFileSystemWalker* pCallback)
{
	F_ASSERT(BasePath.IsDirectoryPath());

	FPath PatternPath = FPath::ConstructAuto(Pattern);
	FPath PatternFilename = PatternPath.GetFilename();
	FPath FullPathAndPattern = BasePath + PatternPath;
	PatternPath.StripFilename();

	const FPath FullPath = FullPathAndPattern.GetDirectories();

	struct stat Stat;
	struct dirent* pEntry;

	// Walk files
	{
		if (FullPathAndPattern.IsDirectoryPath())
			FullPathAndPattern.SetFilename("*");

		glob_t GlobResult{};
		glob(FullPathAndPattern.GetPtr(), GLOB_TILDE, 0, &GlobResult);

		for (int i = 0; i < GlobResult.gl_pathc; i++)
		{
			const char* pEntry = GlobResult.gl_pathv[i];

			stat(pEntry, &Stat);

			if (!S_ISDIR(Stat.st_mode))
				pCallback->OnWalkFile(BasePath, PatternPath + FPath::ConstructFilename(pEntry).GetFilename());
		}

		globfree(&GlobResult);
	}

	// Walk directories
	{
		FullPathAndPattern.StripFilename();

		DIR* hDir = opendir(FullPathAndPattern.IsEmpty() ? "." : FullPathAndPattern.GetPtr());
		if (hDir == nullptr)
			return false;

		FString StatPath;

		while ((pEntry = readdir(hDir)) != nullptr)
		{
			if (pEntry->d_name[0] == '.')
				continue;

			StatPath = FullPathAndPattern;
			StatPath += pEntry->d_name;

			stat(StatPath.GetPtr(), &Stat);

			if (S_ISDIR(Stat.st_mode))
			{
				const FPath DirectoryPath = PatternPath + FPath::ConstructDirectory(pEntry->d_name);

				pCallback->OnEnterDirectory(BasePath, DirectoryPath);

				if (bRecursive)
				{
					FPath NewPattern = DirectoryPath;
					NewPattern.SetFilename(PatternFilename);
					FFileSystem::Walk(BasePath, NewPattern, true, pCallback);
				}

				pCallback->OnLeaveDirectory(BasePath, DirectoryPath);
			}
		}

		closedir(hDir);
	}

	return true;
}

// ----------------------------------------------------------------
// Function:	FileCopy
// Description:	N/A
// ----------------------------------------------------------------
bool FFileSystem::FileCopy(const FString& SourceFile, const FString& DestinationFile)
{
	// Open source file
	const int source = open(SourceFile.GetPtr(), O_RDONLY, 0);
	if (source == -1)
		return false;

	// Open destination file
	const int dest = open(DestinationFile.GetPtr(), O_WRONLY | O_CREAT | O_TRUNC, 0777);
	if (dest == -1)
	{
		close(source);
		return false;
	}

	// Copy
	const int BUFFER_SIZE = 8192;
	char buf[BUFFER_SIZE];
	size_t size;

	while ((size = read(source, buf, BUFFER_SIZE)) > 0) {
		F_VERIFY( write(dest, buf, size) == size );
	}

	// Close
	close(source);
	close(dest);

	return true;
}

// ----------------------------------------------------------------
// Function:	DirectoryCreate
// Description:	N/A
// ----------------------------------------------------------------
bool FFileSystem::DirectoryCreate(const FString& Directory)
{
	return mkdir(Directory.GetPtr(), 0777) == 0;
}

// ----------------------------------------------------------------
// Function:	DirectoryDelete
// Description:	N/A
// ----------------------------------------------------------------
bool FFileSystem::DirectoryDelete(const FString& Directory)
{
	return rmdir(Directory.GetPtr()) == 0;
}

// ----------------------------------------------------------------
// Function:	DirectoryChange
// Description:	N/A
// ----------------------------------------------------------------
bool FFileSystem::DirectoryChange(const FString& Path)
{
	return chdir(Path.GetPtr()) == 0;
}

// ----------------------------------------------------------------
// Function:	DirectoryGetCurrent
// Description:	N/A
// ----------------------------------------------------------------
FPath FFileSystem::DirectoryGetCurrent()
{
	char cwd[1024];
	F_VERIFY( getcwd(cwd, sizeof(cwd)) != nullptr );
	return FPath::ConstructDirectory(cwd);
}

// ----------------------------------------------------------------
// Function:	DirectoryExists
// Description:	N/A
// ----------------------------------------------------------------
bool FFileSystem::DirectoryExists(const FString& Path)
{
	struct stat s;
	return stat(Path.GetPtr(), &s) == 0 && S_ISDIR(s.st_mode);
}

// ----------------------------------------------------------------
// Function:	FileTouch
// Description:	N/A
// ----------------------------------------------------------------
bool FFileSystem::FileTouch(const FString& File, bool bAllowCreate)
{
	const auto ErrorCode = utime(File.GetPtr(), NULL);
	if (ErrorCode == -1 && errno == ENOENT && bAllowCreate)
	{
		FILE* pFile = fopen(File.GetPtr(), "w");
		if (pFile)
		{
			fclose(pFile);
			return true;
		}
	}

	return false;
}

// ----------------------------------------------------------------
// Function:	FileInfo
// Description:	N/A
// ----------------------------------------------------------------
bool FFileSystem::FileInfo(const FString& Filename, FFileInfo& rInfo)
{
	struct stat Stat;
	if (stat(Filename.GetPtr(), &Stat) != 0 || !S_ISREG(Stat.st_mode))
		return false;

	rInfo.m_Size = fint(Stat.st_size);
#if defined F_PLATFORM_OSX
	rInfo.m_ModifiedTime = uint64(Stat.st_mtimespec.tv_sec) * 1000000000ull + uint64(Stat.st_mtimespec.tv_nsec);
#else
	rInfo.m_ModifiedTime = uint64(Stat.st_mtim.tv_sec) * 1000000000ull + uint64(Stat.st_mtim.tv_nsec);
#endif

	const uint64 aChangeData[] = { rInfo.m_ModifiedTime, uint64(rInfo.m_Size) };
	rInfo.m_ChangeId = FHash64(aChangeData, sizeof(aChangeData));

	return true;
}

// ----------------------------------------------------------------
// Function:	FileTime
// Description:	N/A
// ----------------------------------------------------------------
uint64 FFileSystem::FileTime(const FString& File, LTime Time)
{
	struct stat s;
	if (stat(File.GetPtr(), &s) == 0)
		return Time == LTime::CREATED ? s.st_ctime : s.st_mtime;

	return 0;
}

// ----------------------------------------------------------------
// Function:	FileTimeLocal
// Description:	N/A
// ----------------------------------------------------------------
FString FFileSystem::FileTimeLocal(const FString& File, LTime Time)
{
	struct stat s;
	if (stat(File.GetPtr(), &s) == 0)
	{
		const time_t time = Time == LTime::CREATED ? s.st_ctime : s.st_mtime;

		char aBuffer[80];
		struct tm lt;
		localtime_r(&time, &lt);
		strftime(aBuffer, sizeof(aBuffer), "%F %X", &lt);

		return aBuffer;
	}

	return "";
}

// ----------------------------------------------------------------
// Function:	EnumerateDrives
// Description:	N/A
// ----------------------------------------------------------------
FArray<FPath> FFileSystem::EnumerateDrives()
{
	return FArray<FPath>{ FPath::ConstructDirectory("/") };
}

#endif
