// ----------------------------------------------------------------
// File: directorymount.cpp
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#include <framework/base/platform/fileinfo.h>
#include <framework/base/platform/filesystem.h>
#include "directorymount.h"
#include "filestream.h"

// ----------------------------------------------------------------
// Function:	FDirectoryMount
// Description:	N/A
// ----------------------------------------------------------------
FDirectoryMount::FDirectoryMount(const FPath& Directory, bool bWritable)
	: m_Directory(Directory)
	, m_bWritable(bWritable)
{
	F_ASSERT(Directory.IsDirectoryPath());
}

// ----------------------------------------------------------------
// Function:	OpenRead
// Description:	N/A
// ----------------------------------------------------------------
FUniquePtr<FReader> FDirectoryMount::OpenRead(const FPath& RelativePath)
{
	F_ASSERT(RelativePath.IsRelative());

	FUniquePtr<FReader> Reader(new FBlockFileReader(m_Directory + RelativePath));
	if (Reader->IsReady())
		return Reader;

	return nullptr;
}

// ----------------------------------------------------------------
// Function:	OpenWrite
// Description:	N/A
// ----------------------------------------------------------------
FUniquePtr<FWriter> FDirectoryMount::OpenWrite(const FPath& RelativePath)
{
	F_ASSERT(RelativePath.IsRelative());

	if (!m_bWritable)
		return nullptr;

	const FPath FullPath = m_Directory + RelativePath;
	if (!FullPath.CreateDirectoriesOnDisk())
		return nullptr;

	FUniquePtr<FWriter> Writer(new FBlockFileWriter(FullPath));
	if (Writer->IsReady())
		return Writer;

	return nullptr;
}

// ----------------------------------------------------------------
// Function:	DeleteFile
// Description:	N/A
// ----------------------------------------------------------------
bool FDirectoryMount::DeleteFile(const FPath& RelativePath)
{
	F_ASSERT(RelativePath.IsRelative());

	if (!m_bWritable)
		return false;

	const FPath FullPath = m_Directory + RelativePath;
	FFileInfo Info;
	return FFileSystem::GetFileInfo(FullPath, Info) && Info.IsFile() && FFileSystem::DeleteFile(FullPath);
}

// ----------------------------------------------------------------
// Function:	Walk
// Description:	N/A
// ----------------------------------------------------------------
bool FDirectoryMount::Walk(const FPath& BasePath, const FString& Pattern, bool bRecursive, FFileSystemWalker& rWalker) const
{
	F_ASSERT(BasePath.IsRelative());
	F_ASSERT(BasePath.IsDirectoryPath());

	class LWalker final : public FFileSystemWalker
	{
	public:
		LWalker(const FPath& BasePath, FFileSystemWalker& rWalker)
			: m_BasePath(BasePath)
			, m_rWalker(rWalker)
		{
		}

		virtual void OnWalkFile(const FPath&, const FPath& FilePath) override
		{
			m_rWalker.OnWalkFile(m_BasePath, FilePath);
		}

		virtual void OnEnterDirectory(const FPath&, const FPath& DirectoryPath) override
		{
			m_rWalker.OnEnterDirectory(m_BasePath, DirectoryPath);
		}

		virtual void OnLeaveDirectory(const FPath&, const FPath& DirectoryPath) override
		{
			m_rWalker.OnLeaveDirectory(m_BasePath, DirectoryPath);
		}

	private:
		const FPath& m_BasePath;
		FFileSystemWalker& m_rWalker;
	};

	LWalker Walker(BasePath, rWalker);
	return FFileSystem::Walk(m_Directory + BasePath, Pattern, bRecursive, Walker);
}

// ----------------------------------------------------------------
// Function:	GetFileInfo
// Description:	N/A
// ----------------------------------------------------------------
bool FDirectoryMount::GetFileInfo(const FPath& RelativePath, FFileInfo& rInfo) const
{
	F_ASSERT(RelativePath.IsRelative());

	return FFileSystem::GetFileInfo(m_Directory + RelativePath, rInfo);
}

// ----------------------------------------------------------------
// Function:	GetPhysicalPath
// Description:	N/A
// ----------------------------------------------------------------
bool FDirectoryMount::GetPhysicalPath(const FPath& VirtualPath, FPath& rPhysicalPath) const
{
	F_ASSERT(VirtualPath.IsRelative());

	rPhysicalPath = m_Directory + VirtualPath;

	return true;
}

// ----------------------------------------------------------------
// Function:	GetDescription
// Description:	N/A
// ----------------------------------------------------------------
FString FDirectoryMount::GetDescription() const
{
	return FStringFormat("directory %s", m_Directory.GetPtr());
}
