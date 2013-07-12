#include <framework/base/hash.h>
#include "pak.h"

FInputStream& operator >> (FInputStream& s, PAKHeader& v)
{
	s.Read(v.m_Magic, 4);
	return s >> v.m_DirectoryOffset >> v.m_DirectoryLength;
}

FInputStream& operator >> (FInputStream& s, PAKFile& v)
{
	s.Read(v.m_Filename, 56);
	return s >> v.m_Offset >> v.m_Length;
}

// ----------------------------------------------------------------
// Function:	Open
// Description: N/A
// ----------------------------------------------------------------
bool PAK::Open(const FString& Filename)
{
	if (!m_SourceFile.Open(Filename))
		return false;

	PAKHeader Header;
	m_SourceFile >> Header;

	if (FStrCompare(Header.m_Magic, "PACK", 4))
		return false;

	// Read directory
	int nFiles = Header.m_DirectoryLength / sizeof(PAKFile);

	m_Directory.Reserve(nFiles);
	m_SourceFile.Seek(F_SEEK_BEGIN, Header.m_DirectoryOffset);

	for (int i = 0; i < nFiles; i++)
	{
		PAKFile File;
		m_SourceFile >> File;
		
		uint32 FileHash = FHash32(File.m_Filename);

		LFile DirectoryFile;
		DirectoryFile.m_Offset = File.m_Offset;
		DirectoryFile.m_Length = File.m_Length;

		m_Directory[FileHash] = DirectoryFile;
	}

	return true;
}

// ----------------------------------------------------------------
// Function:	Close
// Description: N/A
// ----------------------------------------------------------------
void PAK::Close()
{
	m_Directory.Clear();
	m_SourceFile.Close();
}

// ----------------------------------------------------------------
// Function:	GetFile
// Description: N/A
// ----------------------------------------------------------------
bool PAK::GetFile(const FString& Filename, FSharedPtr<FInputStream>& rStream)
{
	uint32 FileHash = FHash32(Filename);

	FMap<uint32, LFile>::LIterator It = m_Directory.Find(FileHash);

	if (It)
	{
		m_SourceFile.Seek(F_SEEK_BEGIN, It->m_Offset);
		rStream.Reset(FNew FInputSubstream(m_SourceFile, It->m_Offset, It->m_Length));
		return true;
	}

	return false;
}
