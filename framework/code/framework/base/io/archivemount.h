// ----------------------------------------------------------------
// File: archivemount.h
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#pragma once

#include "archive.h"
#include "mount.h"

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
	// Returns a description of this archive
	virtual FString GetDescription() const override final;

private:
	FArchiveReader m_Archive;
	FString m_Filename;
};
