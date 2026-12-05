// ----------------------------------------------------------------
// File: virtualfilesystem.h
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#pragma once

#include <framework/base/container/path.h>
#include <framework/base/container/uniquearray.h>
#include <framework/base/types/uniqueptr.h>

class FReader;
class FWriter;
class FMount;
class FFileSystemWalker;
struct FFileInfo;

// ----------------------------------------------------------------
// Class:		FVirtualFileSystem
// Description:	High-level virtual file system with named drives,
//				mount points and containers
// ----------------------------------------------------------------
class FVirtualFileSystem
{
public:
	struct LMountInfo
	{
		FString m_Drive;
		FString m_Description;
		bool m_bWritable = false;
	};

	// Mount a custom backend under a virtual drive (takes ownership). Empty Drive is the default drive
	static bool Mount(const FString& Drive, FUniquePtr<FMount> Mount);
	// Mount a physical directory under a virtual drive
	static bool Mount(const FString& Drive, const FPath& Directory, bool bWritable);
	// Mount multiple physical directories under a virtual drive
	static bool Mount(const FString& Drive, const FArray<FPath>& Directories, bool bLastWritable);
	// Mount current working directory
	static bool MountCWD(bool bWritable);
	// Mount a Zip archive under a virtual drive
	static bool MountArchive(const FString& Drive, const FString& ArchiveFilename);
	// Mount the platform user-preference directory as a named "save" drive. Organization may be empty
	static bool MountSave(const FString& Organization, const FString& AppName, bool bReadOnly = false);
	// Mount the user-preference directory from F_APPLICATION_IDENTITY
	static bool MountSave(bool bReadOnly = false);
	// Mount an in-memory writable drive
	static bool MountRAM(const FString& Drive);
	// Mount an in-memory writable "ram" drive
	static bool MountRAM();
	// Remove every mount under a drive. Returns true if any were removed
	static bool Unmount(const FString& Drive);
	// Remove all mounts and returns the number of mounts removed
	static int UnmountAll();
	// Enumerate mount layers in registration order. Later entries have higher lookup precedence
	static void EnumerateMounts(FArray<LMountInfo>& rMountInfos);

	// Open a virtual path for reading. Returns null if not found
	static FUniquePtr<FReader> OpenRead(const FString& VirtualPath);
	// Open a virtual path for writing in the topmost writable mount of the drive. Returns null otherwise
	static FUniquePtr<FWriter> OpenWrite(const FString& VirtualPath);
	// Returns true if the virtual path resolves to a readable file
	static bool FileExists(const FString& VirtualPath);
	// Returns true if the virtual path resolves to a directory
	static bool DirectoryExists(const FString& VirtualPath);
	// Delete a file in the topmost writable mount of the drive
	static bool DeleteFile(const FString& VirtualPath);
	// Returns metadata for the resolved virtual file
	static bool GetFileInfo(const FString& VirtualPath, FFileInfo& rInfo);
	// Returns the path on disk from a virtual path, or returns false it no physical path exists
	static bool GetPhysicalPath(const FString& VirtualPath, FPath& rPhysicalPath);
	// Walk all files in a virtual directory and optionally the subdirectories
	static bool Walk(const FString& VirtualDirectory, const FString& Pattern, bool bRecursive, FFileSystemWalker& rWalker);
	// Collect all files matching the pattern across the mounts of the drive. Returns drive-qualified virtual paths
	static FUniqueArray<FPath> CollectFiles(const FString& Pattern);
	// Collect files matching a path glob across the mounts. Supports *, ? and ** for recursive directory matching
	static FUniqueArray<FPath> CollectGlob(const FString& Pattern, bool bCaseSensitive = true);
};
