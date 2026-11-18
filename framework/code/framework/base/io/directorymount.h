// ----------------------------------------------------------------
// File: directorymount.h
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#pragma once

#include "mount.h"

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
	// Open a file relative to the directory for writing
	virtual FUniquePtr<FWriter> OpenWrite(const FPath& RelativePath) override final;

	// Delete a file relative to the directory
	virtual bool DeleteFile(const FPath& RelativePath) override final;
	// Walk files and directories relative to the directory
	virtual bool Walk(const FPath& BasePath, const FString& Pattern, bool bRecursive, FFileSystemWalker& rWalker) const override final;

	// Returns metadata for a relative file or directory path
	virtual bool GetFileInfo(const FPath& RelativePath, FFileInfo& rInfo) const override final;
	// Returns the path on disk from a virtual path, or returns false it no physical path exists
	virtual bool GetPhysicalPath(const FPath& VirtualPath, FPath& rPhysicalPath) const override final;
	// Returns a description of this directory
	virtual FString GetDescription() const override final;
	// Returns true if this directory was mounted writable
	virtual bool IsWritable() const override final { return m_bWritable; }

private:
	FPath m_Directory;
	bool m_bWritable;
};
