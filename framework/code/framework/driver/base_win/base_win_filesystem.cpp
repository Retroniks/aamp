// ----------------------------------------------------------------
// File: base_win_filesystem.cpp
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#ifdef F_PLATFORM_WINDOWS

#include <framework/base/platform/fileinfo.h>
#include <framework/base/platform/filesystem.h>
#include <framework/base/container/path.h>
#include <framework/base/hash/hash.h>

#include "windows_h_pre.h"
#include <Windows.h>
#include "windows_h_post.h"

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

	WIN32_FIND_DATA File;

	// Find files
	{
		if (FullPathAndPattern.IsDirectoryPath())
			FullPathAndPattern.SetFilename("*");

		const HANDLE hHandle = FindFirstFileA(FullPathAndPattern.GetPtr(), &File);

		if (hHandle != INVALID_HANDLE_VALUE) do
		{
			if (File.cFileName[0] == '.' || (File.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY))
				continue;

			const FPath FilePath = PatternPath + FPath::ConstructFilename(File.cFileName);
			pCallback->OnWalkFile(BasePath, FilePath);
		}
		while (FindNextFileA(hHandle, &File));

		FindClose(hHandle);
	}

	// Find directories
	{
		FullPathAndPattern.SetFilename("*.");

		const HANDLE hHandle = FindFirstFileA(FullPathAndPattern.GetPtr(), &File);

		if (hHandle != INVALID_HANDLE_VALUE) do
		{
			if (File.cFileName[0] == '\0' || File.cFileName[0] == '.' || !(File.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY))
				continue;

			const FPath DirectoryPath = PatternPath + FPath::ConstructDirectory(File.cFileName);

			pCallback->OnEnterDirectory(BasePath, DirectoryPath);

			if (bRecursive)
			{
				FPath NewPattern = DirectoryPath;
				NewPattern.SetFilename(PatternFilename);
				FFileSystem::Walk(BasePath, NewPattern, true, pCallback);
			}

			pCallback->OnLeaveDirectory(BasePath, DirectoryPath);
		}
		while (FindNextFileA(hHandle, &File));

		FindClose(hHandle);
	}

	return true;
}

// ----------------------------------------------------------------
// Function:	FileCopy
// Description:	N/A
// ----------------------------------------------------------------
bool FFileSystem::FileCopy(const FString& SourceFile, const FString& DestinationFile)
{
	return CopyFileA(SourceFile.GetPtr(), DestinationFile.GetPtr(), false) != 0;
}

// ----------------------------------------------------------------
// Function:	DirectoryCreate
// Description:	N/A
// ----------------------------------------------------------------
bool FFileSystem::DirectoryCreate(const FString& Directory)
{
	return CreateDirectoryA(Directory.GetPtr(), nullptr) != 0;
}

// ----------------------------------------------------------------
// Function:	DirectoryDelete
// Description:	N/A
// ----------------------------------------------------------------
bool FFileSystem::DirectoryDelete(const FString& Directory)
{
	return RemoveDirectoryA(Directory.GetPtr()) != 0;
}

// ----------------------------------------------------------------
// Function:	DirectoryChange
// Description:	N/A
// ----------------------------------------------------------------
bool FFileSystem::DirectoryChange(const FString& Path)
{
	return SetCurrentDirectoryA(Path.GetPtr()) != 0;
}

// ----------------------------------------------------------------
// Function:	DirectoryGetCurrent
// Description:	N/A
// ----------------------------------------------------------------
FPath FFileSystem::DirectoryGetCurrent()
{
	char aWorkingDirectory[MAX_PATH];
	GetCurrentDirectoryA(sizeof(aWorkingDirectory), aWorkingDirectory);
	return FPath::ConstructDirectory(aWorkingDirectory);
}

// ----------------------------------------------------------------
// Function:	DirectoryExists
// Description:	N/A
// ----------------------------------------------------------------
bool FFileSystem::DirectoryExists(const FString& Path)
{
	const DWORD dwAttrib = GetFileAttributes(Path.GetPtr());
	return (dwAttrib != INVALID_FILE_ATTRIBUTES) && (dwAttrib & FILE_ATTRIBUTE_DIRECTORY);
}

// ----------------------------------------------------------------
// Function:	FileTouch
// Description:	N/A
// ----------------------------------------------------------------
bool FFileSystem::FileTouch(const FString& File, bool bAllowCreate)
{
	const HANDLE hFile = CreateFile(
		File.GetPtr(),
		GENERIC_READ | GENERIC_WRITE,
		FILE_SHARE_WRITE | FILE_SHARE_READ | FILE_SHARE_DELETE,
		NULL,
		bAllowCreate ? OPEN_ALWAYS : OPEN_EXISTING,
		FILE_ATTRIBUTE_NORMAL,
		NULL
	);

	if (hFile != INVALID_HANDLE_VALUE)
	{
		FILETIME FileTime;
		SYSTEMTIME SystemTime;

		GetSystemTime(&SystemTime);
		if (SystemTimeToFileTime(&SystemTime, &FileTime))
			SetFileTime(hFile, (LPFILETIME)NULL, (LPFILETIME)NULL, &FileTime);
		CloseHandle(hFile);

		return true;
	}

	return false;
}

// ----------------------------------------------------------------
// Function:	FileInfo
// Description:	N/A
// ----------------------------------------------------------------
bool FFileSystem::FileInfo(const FString& Filename, FFileInfo& rInfo)
{
	WIN32_FILE_ATTRIBUTE_DATA Data;
	if (GetFileAttributesExA(Filename.GetPtr(), GetFileExInfoStandard, &Data) == 0)
		return false;
	if (Data.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY)
		return false;

	rInfo.m_Size = fint((uint64(Data.nFileSizeHigh) << 32) | uint64(Data.nFileSizeLow));
	rInfo.m_ModifiedTime = (uint64(Data.ftLastWriteTime.dwHighDateTime) << 32) | uint64(Data.ftLastWriteTime.dwLowDateTime);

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
	const HANDLE hFile = CreateFile(File.GetPtr(), GENERIC_READ, FILE_SHARE_READ, NULL, OPEN_EXISTING, 0, NULL);
	if (hFile != INVALID_HANDLE_VALUE)
	{
		FILETIME CreatedTime;
		FILETIME ModifiedTime;

		GetFileTime(hFile, &CreatedTime, nullptr, &ModifiedTime);
		CloseHandle(hFile);

		if (Time == LTime::CREATED)
			return ((uint64)CreatedTime.dwHighDateTime << 32) | (uint64)CreatedTime.dwLowDateTime;
		else
			return ((uint64)ModifiedTime.dwHighDateTime << 32) | (uint64)ModifiedTime.dwLowDateTime;
	}

	return 0;
}

// ----------------------------------------------------------------
// Function:	FileTimeLocal
// Description:	N/A
// ----------------------------------------------------------------
FString FFileSystem::FileTimeLocal(const FString& File, LTime Time)
{
	const HANDLE hFile = CreateFile(File.GetPtr(), GENERIC_READ, FILE_SHARE_READ, NULL, OPEN_EXISTING, 0, NULL);
	if (hFile != INVALID_HANDLE_VALUE)
	{
		FILETIME CreatedTime;
		FILETIME ModifiedTime;
		SYSTEMTIME SystemTime;

		GetFileTime(hFile, &CreatedTime, nullptr, &ModifiedTime);
		CloseHandle(hFile);

		if (Time == LTime::CREATED)
			FileTimeToSystemTime(&CreatedTime, &SystemTime);
		else
			FileTimeToSystemTime(&ModifiedTime, &SystemTime);

		return FStringFormat("%.4i-%.2i-%.2i", SystemTime.wYear, SystemTime.wMonth, SystemTime.wDay);
	}

	return "";
}

// ----------------------------------------------------------------
// Function:	EnumerateDrives
// Description:	N/A
// ----------------------------------------------------------------
FArray<FPath> FFileSystem::EnumerateDrives()
{
	FArray<FPath> Drives;

	DWORD Mask = GetLogicalDrives();
	for (char Drive = 'A'; Drive <= 'Z'; Drive++, Mask >>= 1)
	{
		if (Mask & 1)
			Drives.PushBack(FPath::ConstructDirectory(FStringFormat("%c:/", Drive)));
	}

	return Drives;
}

#endif
