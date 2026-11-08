// ----------------------------------------------------------------
// File: archive.cpp
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#include <sdk/miniz/miniz.h>
#include <framework/base/io/stream.h>
#include <framework/base/io/memorystream.h>
#include <framework/base/platform/fileinfo.h>
#include <framework/base/container/path.h>
#include <framework/base/hash/hash.h>
#include "archive.h"

// ----------------------------------------------------------------
// Class:		FArchiveMemoryReader
// Description:	N/A
// ----------------------------------------------------------------
class FArchiveMemoryReader : public FMemoryReader
{
public:
	FArchiveMemoryReader(void* pData, int Size, const char* pFilename)
		: FMemoryReader(pData, Size, pFilename)
		, m_pData(pData)
	{ }

	~FArchiveMemoryReader() { mz_free(m_pData); }

private:
	void* m_pData;
};

// ----------------------------------------------------------------
// Function:	FArchiveReader
// Description:	N/A
// ----------------------------------------------------------------
FArchiveReader::FArchiveReader()
{
}

// ----------------------------------------------------------------
// Function:	~FArchiveReader
// Description:	N/A
// ----------------------------------------------------------------
FArchiveReader::~FArchiveReader()
{
	Close();
}

// ----------------------------------------------------------------
// Function:	Open
// Description:	N/A
// ----------------------------------------------------------------
bool FArchiveReader::Open(const FString& Filename)
{
	Close();

	m_pArchive = new mz_zip_archive;
	FMemory::Zero(*(mz_zip_archive*)m_pArchive);

	if (mz_zip_reader_init_file_v2((mz_zip_archive*)m_pArchive, Filename.GetPtr(), 0, 0, 0) == MZ_FALSE)
	{
		delete (mz_zip_archive*)m_pArchive;
		m_pArchive = nullptr;
		return false;
	}

	m_Filename = Filename;

	return true;
}

// ----------------------------------------------------------------
// Function:	Close
// Description:	N/A
// ----------------------------------------------------------------
void FArchiveReader::Close()
{
	if (m_pArchive)
	{
		mz_zip_reader_end((mz_zip_archive*)m_pArchive);
		delete (mz_zip_archive*)m_pArchive;
		m_pArchive = nullptr;
	}

	m_Filename.Clear();
}

// ----------------------------------------------------------------
// Function:	GetNumFiles
// Description:	N/A
// ----------------------------------------------------------------
int FArchiveReader::GetNumFiles() const
{
	F_ASSERT(m_pArchive != nullptr);
	return mz_zip_reader_get_num_files((mz_zip_archive*)m_pArchive);
}

// ----------------------------------------------------------------
// Function:	GetFileInfo
// Description:	N/A
// ----------------------------------------------------------------
bool FArchiveReader::GetFileInfo(const FString& Filename, FFileInfo& rInfo) const
{
	F_ASSERT(m_pArchive != nullptr);

	const int iFile = mz_zip_reader_locate_file((mz_zip_archive*)m_pArchive, Filename.GetPtr(), nullptr, 0);
	if (iFile < 0)
		return false;

	mz_zip_archive_file_stat Stat;
	if (mz_zip_reader_file_stat((mz_zip_archive*)m_pArchive, iFile, &Stat) == MZ_FALSE)
		return false;

	const uint64 aChangeData[] = { uint64(Stat.m_crc32), uint64(Stat.m_uncomp_size) };

	rInfo.m_Size = fint(Stat.m_uncomp_size);
	rInfo.m_ModifiedTime = uint64(Stat.m_time);
	rInfo.m_ChangeId = FHash64(aChangeData, sizeof(aChangeData));

	return true;
}

// ----------------------------------------------------------------
// Function:	GetFilename
// Description:	N/A
// ----------------------------------------------------------------
FPath FArchiveReader::GetFilename(int iFile) const
{
	F_ASSERT(m_pArchive != nullptr);

	mz_zip_archive_file_stat Stat;
	F_VERIFY(mz_zip_reader_file_stat((mz_zip_archive*)m_pArchive, iFile, &Stat) == MZ_TRUE);

	return FPath::ConstructFilename(Stat.m_filename);
}

// ----------------------------------------------------------------
// Function:	IsDirectory
// Description:	N/A
// ----------------------------------------------------------------
bool FArchiveReader::IsDirectory(int iFile) const
{
	F_ASSERT(m_pArchive != nullptr);

	return mz_zip_reader_is_file_a_directory((mz_zip_archive*)m_pArchive, iFile) == MZ_TRUE;
}

// ----------------------------------------------------------------
// Function:	GetFile
// Description:	N/A
// ----------------------------------------------------------------
FUniquePtr<FReader> FArchiveReader::GetFile(int iFile)
{
	F_ASSERT(m_pArchive != nullptr);

	mz_zip_archive_file_stat Stat;
	if (mz_zip_reader_file_stat((mz_zip_archive*)m_pArchive, iFile, &Stat) == MZ_FALSE)
		return nullptr;

	size_t Size;
	void* pData = mz_zip_reader_extract_to_heap((mz_zip_archive*)m_pArchive, iFile, &Size, 0);

	if (pData)
	{
		FUniquePtr<FReader> Reader;
		Reader.Reset(new FArchiveMemoryReader(pData, (int)Size, Stat.m_filename));
		return Reader;
	}
	else
		FLog::Warning("[FArchiveReader] Failed to open file '%s' with error message '%s'", Stat.m_filename, mz_zip_get_error_string(mz_zip_get_last_error((mz_zip_archive*)m_pArchive)));

	return nullptr;
}

// ----------------------------------------------------------------
// Function:	GetFile
// Description:	N/A
// ----------------------------------------------------------------
FUniquePtr<FReader> FArchiveReader::GetFile(const FString& Filename)
{
	F_ASSERT(m_pArchive != nullptr);

	size_t Size;
	void* pContents = mz_zip_reader_extract_file_to_heap((mz_zip_archive*)m_pArchive, Filename.GetPtr(), &Size, 0);

	if (pContents)
	{
		FUniquePtr<FReader> Reader;
		Reader.Reset(new FArchiveMemoryReader(pContents, (int)Size, Filename.GetPtr()));
		return Reader;
	}
	else
		FLog::Warning("[FArchiveReader] Failed to open file '%s' with error message '%s'", Filename.GetPtr(), mz_zip_get_error_string(mz_zip_get_last_error((mz_zip_archive*)m_pArchive)));

	return nullptr;
}

// ----------------------------------------------------------------
// Function:	OpenFile
// Description:	Open archive and file from a compound path
// ----------------------------------------------------------------
FUniquePtr<FReader> FArchiveReader::OpenFile(const FString& CompoundPath)
{
	const int Position = CompoundPath.FindCaseInsensitive(".zip/");
	if (Position < 0)
		return nullptr;

	const FString ArchivePath = CompoundPath.GetSubstring(0, Position + 4);
	const FString InternalPath = CompoundPath.GetSubstring(Position + 5);

	// Reopening parses the whole central directory, which is slow for large archives
	if (m_pArchive == nullptr || ArchivePath != m_Filename)
	{
		if (!Open(ArchivePath))
			return nullptr;
	}

	return GetFile(InternalPath);
}

//////////////////////////////////////////////////////////////////////////

// ----------------------------------------------------------------
// Function:	FArchiveWriter
// Description:	N/A
// ----------------------------------------------------------------
FArchiveWriter::FArchiveWriter()
{
}

// ----------------------------------------------------------------
// Function:	~FArchiveWriter
// Description:	N/A
// ----------------------------------------------------------------
FArchiveWriter::~FArchiveWriter()
{
	Close();
}

// ----------------------------------------------------------------
// Function:	Open
// Description:	N/A
// ----------------------------------------------------------------
bool FArchiveWriter::Open(const FString& Filename)
{
	Close();

	m_pArchive = new mz_zip_archive;
	FMemory::Zero(*(mz_zip_archive*)m_pArchive);

	if (mz_zip_writer_init_file_v2((mz_zip_archive*)m_pArchive, Filename.GetPtr(), 0, 0) == MZ_FALSE)
	{
		delete (mz_zip_archive*)m_pArchive;
		m_pArchive = nullptr;
		return false;
	}

	return true;
}

// ----------------------------------------------------------------
// Function:	Close
// Description:	N/A
// ----------------------------------------------------------------
void FArchiveWriter::Close()
{
	if (m_pArchive)
	{
		mz_zip_writer_finalize_archive((mz_zip_archive*)m_pArchive);
		mz_zip_writer_end((mz_zip_archive*)m_pArchive);
		delete (mz_zip_archive*)m_pArchive;
		m_pArchive = nullptr;
	}
}

// ----------------------------------------------------------------
// Function:	AddFile
// Description:	N/A
// ----------------------------------------------------------------
bool FArchiveWriter::AddFile(const FString& Filename, const FString& DiskFilename, uint CompressionLevel)
{
	F_ASSERT(CompressionLevel <= 10);
	return mz_zip_writer_add_file((mz_zip_archive*)m_pArchive, Filename.GetPtr(), DiskFilename.GetPtr(), "", 0, CompressionLevel | MZ_ZIP_FLAG_WRITE_ZIP64) != 0;
}

// ----------------------------------------------------------------
// Function:	AddFile
// Description:	N/A
// ----------------------------------------------------------------
bool FArchiveWriter::AddFile(const FString& Filename, const void* pContents, fint Size, uint CompressionLevel)
{
	F_ASSERT(CompressionLevel <= 10);
	return mz_zip_writer_add_mem((mz_zip_archive*)m_pArchive, Filename.GetPtr(), pContents, (size_t)Size, CompressionLevel | MZ_ZIP_FLAG_WRITE_ZIP64) != 0;
}
