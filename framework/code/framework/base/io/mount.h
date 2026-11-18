// ----------------------------------------------------------------
// File: mount.h
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#pragma once

#include <framework/base/container/path.h>
#include <framework/base/types/uniqueptr.h>
#include "stream.h"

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
	// Open a file relative to this mount for writing. Returns null if unsupported
	virtual FUniquePtr<FWriter> OpenWrite(const FPath& /*RelativePath*/) { return nullptr; }

	// Delete a file relative to this mount. Returns false if unsupported
	virtual bool DeleteFile(const FPath& /*RelativePath*/) { return false; }
	// Walk files and directories relative to BasePath
	virtual bool Walk(const FPath& BasePath, const FString& Pattern, bool bRecursive, FFileSystemWalker& rWalker) const pure;

	// Returns metadata for a relative file or directory path
	virtual bool GetFileInfo(const FPath& RelativePath, FFileInfo& rInfo) const pure;
	// Returns the path on disk from a virtual path, or returns false it no physical path exists
	virtual bool GetPhysicalPath(const FPath& /*VirtualPath*/, FPath& /*rPhysicalPath*/) const { return false; }
	// Returns a description of this backend
	virtual FString GetDescription() const pure;
	// Returns true if this backend supports writing
	virtual bool IsWritable() const { return false; }
};
