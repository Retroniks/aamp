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
	// Mount the platform user-preference directory as a writable "save" drive. Organization may be empty
	static bool MountSave(const FString& Organization, const FString& AppName);
	// Remove every mount under a drive. Returns true if any were removed
	static bool Unmount(const FString& Drive);
	// Remove all mounts and returns the number of mounts removed
	static int UnmountAll();

	// Open a virtual path for reading. Returns null if not found
	static FUniquePtr<FReader> OpenRead(const FString& VirtualPath);
	// Open a virtual path for writing in the topmost writable mount of its drive. Returns null otherwise
	static FUniquePtr<FWriter> OpenWrite(const FString& VirtualPath);
	// Returns true if the virtual path resolves to a readable file
	static bool FileExists(const FString& VirtualPath);
	// Returns true if the virtual path resolves to a directory
	static bool DirectoryExists(const FString& VirtualPath);
	// Delete a file in the topmost writable mount of its drive
	static bool DeleteFile(const FString& VirtualPath);
	// Returns metadata for the resolved virtual file
	static bool GetFileInfo(const FString& VirtualPath, FFileInfo& rInfo);
	// Walk all files in a virtual directory and optionally its subdirectories
	static bool Walk(const FPath& BasePath, const FString& Pattern, bool bRecursive, FFileSystemWalker& rWalker);
	// Collect all files matching the pattern across the drive's mounts. Returns drive-qualified virtual paths
	static FUniqueArray<FPath> CollectFiles(const FString& Pattern);
	// Collect files matching a path glob across the drive's mounts. Supports *, ? and ** for recursive directory matching
	static FUniqueArray<FPath> CollectGlob(const FString& Pattern);
};
