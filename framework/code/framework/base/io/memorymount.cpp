// ----------------------------------------------------------------
// File: memorymount.cpp
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#include <framework/base/platform/fileinfo.h>
#include <framework/base/platform/filesystem.h>
#include <framework/base/platform/platform.h>
#include <framework/base/container/hashmap.h>
#include <framework/base/container/stringtools.h>
#include <framework/base/concurrency/mutex.h>
#include <framework/base/hash/hash.h>
#include <framework/base/memory/memory.h>
#include "memorymount.h"
#include "memorystream.h"

// ----------------------------------------------------------------
// Class:		FMemoryMount::LFile
// Description:	An immutable memory file snapshot
// ----------------------------------------------------------------
class FMemoryMount::LFile
{
public:
	FArray<uint8> m_Data;
	FFileInfo m_Info;
};

// ----------------------------------------------------------------
// Class:		FMemoryMount::LState
// Description:	Shared memory mount file table
// ----------------------------------------------------------------
class FMemoryMount::LState
{
public:
	FMutex m_Mutex;
	FHashMap<FString, FSharedPtr<LFile>> m_Files;
};

// ----------------------------------------------------------------
// Class:		LMemoryWalkSnapshot
// Description:	Walks an immutable list of memory mount filenames
// ----------------------------------------------------------------
class LMemoryWalkSnapshot
{
public:
	LMemoryWalkSnapshot(const FPath& BasePath, const FString& SearchDirectory, const FPath& PatternPath, const FPath& PatternFilename, const FArray<FString>& Filenames, bool bRecursive, FFileSystemWalker& rWalker)
		: m_BasePath(BasePath)
		, m_PatternFilename(PatternFilename)
		, m_Filenames(Filenames)
		, m_bRecursive(bRecursive)
		, m_rWalker(rWalker)
	{
		WalkDirectory(SearchDirectory, PatternPath);
	}

private:
	void WalkDirectory(const FString& SearchDirectory, const FPath& RelativeDirectory)
	{
		FArray<FString> Files;
		FArray<FString> Directories;

		for (const FString& Filename : m_Filenames)
		{
			if (!Filename.BeginsWith(SearchDirectory, true))
				continue;

			const FString Remainder = Filename.GetSubstring(SearchDirectory.GetLength());
			if (Remainder.IsEmpty())
				continue;

			const int iSlash = Remainder.Find('/');
			if (iSlash == F_STRING_INVALID_POSITION)
			{
				if (FStringTools::MatchWildcards(Remainder.GetPtr(), m_PatternFilename.GetPtr()))
					Files.PushBack(Remainder);
			}
			else
			{
				const FString Directory = Remainder.GetSubstring(0, iSlash);
				bool bDirectoryExists = false;
				for (const FString& ExistingDirectory : Directories)
				{
					if (ExistingDirectory == Directory)
					{
						bDirectoryExists = true;
						break;
					}
				}
				if (!bDirectoryExists)
					Directories.PushBack(Directory);
			}
		}

		Files.Sort();
		Directories.Sort();
		for (const FString& Filename : Files)
			m_rWalker.OnWalkFile(m_BasePath, RelativeDirectory + FPath::ConstructFilename(Filename));

		for (const FString& DirectoryName : Directories)
		{
			const FPath Directory = RelativeDirectory + FPath::ConstructDirectory(DirectoryName);
			m_rWalker.OnEnterDirectory(m_BasePath, Directory);
			if (m_bRecursive)
				WalkDirectory(SearchDirectory + DirectoryName + "/", Directory);
			m_rWalker.OnLeaveDirectory(m_BasePath, Directory);
		}
	}

private:
	const FPath& m_BasePath;
	const FPath& m_PatternFilename;
	const FArray<FString>& m_Filenames;
	bool m_bRecursive;
	FFileSystemWalker& m_rWalker;
};

// ----------------------------------------------------------------
// Class:		FMemoryMount::LReader
// Description:	Reader over a memory file snapshot
// ----------------------------------------------------------------
class FMemoryMount::LReader final : public FReader
{
public:
	// Construct from a memory file snapshot
	LReader(const FSharedPtr<LFile>& File)
		: m_File(File)
	{
	}

	// Read data and returns the number of bytes read
	virtual fint Read(void* pDest, fint nBytes) override final
	{
		const fint nBytesLeft = GetSize() - m_Position;
		if (nBytes > nBytesLeft)
			nBytes = nBytesLeft;

		if (nBytes > 0)
			FMemory::Copy(pDest, m_File->m_Data.GetPtr() + m_Position, int(nBytes));
		m_Position += nBytes;

		return nBytes;
	}

	// Seek
	virtual bool Seek(FSeekOrigin Origin, fint Offset) override final
	{
		fint Position = m_Position;
		switch (Origin)
		{
			case FSeekOrigin::BEGIN:
				Position = Offset;
				break;
			case FSeekOrigin::END:
				Position = GetSize() + Offset;
				break;
			case FSeekOrigin::CURRENT:
				Position += Offset;
				break;
		}

		if (Position < 0 || Position > GetSize())
			return false;

		m_Position = Position;
		return true;
	}

	// Ready to use
	virtual bool IsReady() const override final { return true; }
	// Size of the snapshot in bytes
	virtual fint GetSize() const override final { return m_File->m_Data.GetNum(); }
	// Position in the stream
	virtual fint GetPosition() const override final { return m_Position; }

private:
	FSharedPtr<LFile> m_File;
	fint m_Position = 0;
};

// ----------------------------------------------------------------
// Class:		FMemoryMount::LWriter
// Description:	Writer that commits a memory file snapshot on flush
// ----------------------------------------------------------------
class FMemoryMount::LWriter final : public FWriter
{
public:
	// Construct for a mount-relative path
	LWriter(const FSharedPtr<LState>& State, const FString& RelativePath)
		: m_State(State)
		, m_RelativePath(RelativePath)
	{
	}
	// Destruct and commit pending data
	virtual ~LWriter()
	{
		Flush();
	}

	// Write data
	virtual fint Write(const void* pSrc, fint nBytes) override final
	{
		m_bDirty = true;
		return m_Writer.Write(pSrc, nBytes);
	}

	// Seek
	virtual void Seek(FSeekOrigin Origin, fint Offset) override final
	{
		m_Writer.Seek(Origin, Offset);
	}

	// Commit buffered data
	virtual void Flush() override final
	{
		if (!m_bDirty)
			return;

		FMemoryMount::CommitFile(*m_State, m_RelativePath, m_Writer);
		m_bDirty = false;
	}

	// Ready to use
	virtual bool IsReady() const override final { return true; }
	// Position in the stream
	virtual fint GetPosition() const override final { return m_Writer.GetPosition(); }

private:
	FSharedPtr<LState> m_State;
	FString m_RelativePath;
	FMemoryWriter m_Writer;
	bool m_bDirty = true;
};

// ----------------------------------------------------------------
// Function:	FMemoryMount
// Description:	N/A
// ----------------------------------------------------------------
FMemoryMount::FMemoryMount()
	: m_State(new LState)
{
}

// ----------------------------------------------------------------
// Function:	~FMemoryMount
// Description:	N/A
// ----------------------------------------------------------------
FMemoryMount::~FMemoryMount()
{
}

// ----------------------------------------------------------------
// Function:	OpenRead
// Description:	N/A
// ----------------------------------------------------------------
FUniquePtr<FReader> FMemoryMount::OpenRead(const FPath& RelativePath)
{
	F_ASSERT(RelativePath.IsRelative());

	FSharedPtr<LFile> File;
	{
		F_CRITICAL_SECTION_SCOPE(m_State->m_Mutex);

		const FHashMap<FString, FSharedPtr<LFile>>::LIterator It = m_State->m_Files.Find(RelativePath.GetPosixString());
		if (!It.IsValid())
			return nullptr;

		File = *It;
	}

	return FUniquePtr<FReader>(new LReader(File));
}

// ----------------------------------------------------------------
// Function:	GetFileInfo
// Description:	N/A
// ----------------------------------------------------------------
bool FMemoryMount::GetFileInfo(const FPath& RelativePath, FFileInfo& rInfo) const
{
	F_ASSERT(RelativePath.IsRelative());

	if (RelativePath.IsEmpty())
	{
		rInfo = FFileInfo();
		rInfo.m_Type = FFileInfo::DIRECTORY;
		return true;
	}

	{
		F_CRITICAL_SECTION_SCOPE(m_State->m_Mutex);

		const FHashMap<FString, FSharedPtr<LFile>>::LConstIterator It = m_State->m_Files.Find(RelativePath.GetPosixString());
		if (It.IsValid())
		{
			rInfo = (*It)->m_Info;
			return true;
		}

		FString Directory = RelativePath.GetPosixString();
		if (Directory.IsNonEmpty() && !Directory.EndsWith("/", true))
			Directory += "/";

		for (FHashMap<FString, FSharedPtr<LFile>>::LConstIterator File = m_State->m_Files.GetIterator(); File.IsValid(); ++File)
		{
			if (File.GetKey().BeginsWith(Directory, true))
			{
				rInfo = FFileInfo();
				rInfo.m_Type = FFileInfo::DIRECTORY;
				return true;
			}
		}
	}

	return false;
}

// ----------------------------------------------------------------
// Function:	Walk
// Description:	N/A
// ----------------------------------------------------------------
bool FMemoryMount::Walk(const FPath& BasePath, const FString& Pattern, bool bRecursive, FFileSystemWalker& rWalker) const
{
	F_ASSERT(BasePath.IsRelative());
	F_ASSERT(BasePath.IsDirectoryPath());

	FFileInfo Info;
	if (!GetFileInfo(BasePath, Info) || !Info.IsDirectory())
		return false;

	FPath PatternPath = FPath::ConstructAuto(Pattern);
	const FPath PatternFilename = PatternPath.GetFilename();
	PatternPath.StripFilename();
	const FString SearchDirectory = (BasePath + PatternPath).GetPosixString();

	FArray<FString> Filenames;
	{
		F_CRITICAL_SECTION_SCOPE(m_State->m_Mutex);
		Filenames.Reserve(m_State->m_Files.GetNum());
		for (FHashMap<FString, FSharedPtr<LFile>>::LConstIterator File = m_State->m_Files.GetIterator(); File.IsValid(); ++File)
			Filenames.PushBack(File.GetKey());
	}

	LMemoryWalkSnapshot Snapshot(BasePath, SearchDirectory, PatternPath, PatternFilename, Filenames, bRecursive, rWalker);

	return true;
}

// ----------------------------------------------------------------
// Function:	GetDescription
// Description:	N/A
// ----------------------------------------------------------------
FString FMemoryMount::GetDescription() const
{
	return "RAM drive";
}

// ----------------------------------------------------------------
// Function:	OpenWrite
// Description:	N/A
// ----------------------------------------------------------------
FUniquePtr<FWriter> FMemoryMount::OpenWrite(const FPath& RelativePath)
{
	F_ASSERT(RelativePath.IsRelative());

	return FUniquePtr<FWriter>(new LWriter(m_State, RelativePath.GetPosixString()));
}

// ----------------------------------------------------------------
// Function:	DeleteFile
// Description:	N/A
// ----------------------------------------------------------------
bool FMemoryMount::DeleteFile(const FPath& RelativePath)
{
	F_ASSERT(RelativePath.IsRelative());

	F_CRITICAL_SECTION_SCOPE(m_State->m_Mutex);
	return m_State->m_Files.Remove(RelativePath.GetPosixString());
}

// ----------------------------------------------------------------
// Function:	CommitFile
// Description:	N/A
// ----------------------------------------------------------------
void FMemoryMount::CommitFile(LState& State, const FString& RelativePath, const FMemoryWriter& Writer)
{
	FSharedPtr<LFile> File(new LFile);
	const int nBytes = int(Writer.GetSize());
	File->m_Data.SetNum(nBytes);
	if (nBytes > 0)
		FMemory::Copy(File->m_Data.GetPtr(), Writer.GetPtr(), nBytes);

	File->m_Info.m_Size = nBytes;
	File->m_Info.m_ModifiedTime = uint64(FPlatform::GetLocalTime());
	File->m_Info.m_ChangeId = FHash64(File->m_Data.GetPtr(), nBytes);

	F_CRITICAL_SECTION_SCOPE(State.m_Mutex);
	State.m_Files.Insert(RelativePath, File);
}
