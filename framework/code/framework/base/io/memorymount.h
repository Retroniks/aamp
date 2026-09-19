// ----------------------------------------------------------------
// File: memorymount.h
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#pragma once

#include <framework/base/types/sharedptr.h>
#include "mount.h"

class FMemoryWriter;

// ----------------------------------------------------------------
// Class:		FMemoryMount
// Description:	Mount backed by files stored in memory
// ----------------------------------------------------------------
class FMemoryMount final : public FMount
{
	F_DELETE_COPY_MOVE_ASSIGN(FMemoryMount);

	class LFile;
	class LState;
	class LReader;
	class LWriter;

public:
	FMemoryMount();
	~FMemoryMount();

	// Open a file relative to the memory mount for reading
	virtual FUniquePtr<FReader> OpenRead(const FPath& RelativePath) override final;
	// Open a file relative to the memory mount for writing
	virtual FUniquePtr<FWriter> OpenWrite(const FPath& RelativePath) override final;

	// Delete a file relative to the memory mount
	virtual bool DeleteFile(const FPath& RelativePath) override final;
	// Walk files and directories relative to the memory mount
	virtual bool Walk(const FPath& BasePath, const FString& Pattern, bool bRecursive, FFileSystemWalker& rWalker) const override final;

	// Returns metadata for a relative file or directory path
	virtual bool GetFileInfo(const FPath& RelativePath, FFileInfo& rInfo) const override final;
	// Returns a description of this mount
	virtual FString GetDescription() const override final;
	// Returns true because memory mounts always support writing
	virtual bool IsWritable() const override final { return true; }

private:
	// Store writer contents as a new file snapshot
	static void CommitFile(LState& State, const FString& RelativePath, const FMemoryWriter& Writer);

private:
	FSharedPtr<LState> m_State;
};
