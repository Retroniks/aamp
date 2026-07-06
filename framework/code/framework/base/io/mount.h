// ----------------------------------------------------------------
// File: mount.h
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#pragma once

#include <framework/base/container/path.h>
#include <framework/base/container/uniquearray.h>
#include <framework/base/types/uniqueptr.h>
#include "archive.h"

class FReader;
class FWriter;
class FFileSystemWalker;
struct FFileInfo;

// ----------------------------------------------------------------
// Class:		FMount
// Description:	Abstract mountable backend in FVirtualFileSystem
// ----------------------------------------------------------------
class FMount
{
	F_DELETE_COPY_MOVE_ASSIGN(FMount);

public:
	FMount() = default;
	virtual ~FMount() = default;

	// Open a file relative to this mount for reading. Returns null if absent
	virtual FUniquePtr<FReader> OpenRead(const FPath& RelativePath) pure;
	// Returns metadata for a relative file or directory path
	virtual bool GetFileInfo(const FPath& RelativePath, FFileInfo& rInfo) const pure;
	// Walk files and directories relative to BasePath
	virtual bool Walk(const FPath& BasePath, const FString& Pattern, bool bRecursive, FFileSystemWalker& rWalker) const pure;
	// Append relative paths matching Pattern to rResults
	virtual void CollectFiles(const FString& Pattern, FUniqueArray<FString>& rResults) const pure;

	// Returns true if this backend supports writing
	virtual bool IsWritable() const { return false; }
	// Open a file relative to this mount for writing. Returns null if unsupported
	virtual FUniquePtr<FWriter> OpenWrite(const FPath& /*RelativePath*/) { return nullptr; }
	// Delete a file relative to this mount. Returns false if unsupported
	virtual bool DeleteFile(const FPath& /*RelativePath*/) { return false; }
};

// ----------------------------------------------------------------
// Class:		FDirectoryMount
// Description:	Mount backed by a physical directory on disk
// ----------------------------------------------------------------
class FDirectoryMount final : public FMount
{
	F_DELETE_COPY_MOVE_ASSIGN(FDirectoryMount);

public:
	// Construct from a directory path
	FDirectoryMount(const FPath& Directory, bool bWritable);
	~FDirectoryMount() = default;

	// Open a file relative to the directory for reading
	virtual FUniquePtr<FReader> OpenRead(const FPath& RelativePath) override final;
	// Returns metadata for a relative file or directory path
	virtual bool GetFileInfo(const FPath& RelativePath, FFileInfo& rInfo) const override final;
	// Walk files and directories relative to the directory
	virtual bool Walk(const FPath& BasePath, const FString& Pattern, bool bRecursive, FFileSystemWalker& rWalker) const override final;
	// Collect files matching Pattern relative to the directory
	virtual void CollectFiles(const FString& Pattern, FUniqueArray<FString>& rResults) const override final;

	// Returns true if this directory was mounted writable
	virtual bool IsWritable() const override final { return m_bWritable; }
	// Open a file relative to the directory for writing
	virtual FUniquePtr<FWriter> OpenWrite(const FPath& RelativePath) override final;
	// Delete a file relative to the directory
	virtual bool DeleteFile(const FPath& RelativePath) override final;

private:
	FPath m_Directory;
	bool m_bWritable;
};

// ----------------------------------------------------------------
// Class:		FArchiveMount
// Description:	Mount backed by a Zip archive
// ----------------------------------------------------------------
class FArchiveMount final : public FMount
{
	F_DELETE_COPY_MOVE_ASSIGN(FArchiveMount);

public:
	FArchiveMount() = default;
	~FArchiveMount() = default;

	// Open the archive file. Returns false on failure
	bool Open(const FString& Filename);

	// Open a file inside the archive for reading
	virtual FUniquePtr<FReader> OpenRead(const FPath& RelativePath) override final;
	// Returns metadata for a relative file or directory path
	virtual bool GetFileInfo(const FPath& RelativePath, FFileInfo& rInfo) const override final;
	// Walk files and directories inside the archive
	virtual bool Walk(const FPath& BasePath, const FString& Pattern, bool bRecursive, FFileSystemWalker& rWalker) const override final;
	// Collect files matching Pattern inside the archive
	virtual void CollectFiles(const FString& Pattern, FUniqueArray<FString>& rResults) const override final;

private:
	FArchiveReader m_Archive;
};
