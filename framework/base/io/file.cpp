// ----------------------------------------------------------------
// File: file.cpp
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#include <framework/base/hash.h>
#include <framework/base/libc.h>
#include <framework/base/adt/string.h>
#include <framework/base/adt/path.h>
#include "file.h"

#ifdef F_COMPILER_CL
#	define ftell _ftelli64
#	define fseek _fseeki64
#endif

// ----------------------------------------------------------------
// Function:	GetFormatFromFilename
// Description: N/A
// ----------------------------------------------------------------
static const char* GetFormatFromFilename(const FString& Filename)
{
	int Pos = Filename.FindReverse('.');
	if (Pos == -1)
		return "";

	return Filename.GetPtr() + Pos + 1;
}

// ----------------------------------------------------------------
// Function:	FFileReader
// Description: N/A
// ----------------------------------------------------------------
FFileReader::FFileReader() : m_hFile(F_FILE_INVALID_HANDLE), m_Size(0)
{
}

// ----------------------------------------------------------------
// Function:	FFileReader
// Description: N/A
// ----------------------------------------------------------------
FFileReader::FFileReader(const char* pFilename) : m_hFile(F_FILE_INVALID_HANDLE), m_Size(0), m_SourceHash(0), m_FormatHash(0)
{
	Open(pFilename);
}

// ----------------------------------------------------------------
// Function:	FFileReader
// Description: N/A
// ----------------------------------------------------------------
FFileReader::FFileReader(const FString& Filename) : m_hFile(F_FILE_INVALID_HANDLE), m_Size(0), m_SourceHash(0), m_FormatHash(0)
{
	Open(Filename);
}

// ----------------------------------------------------------------
// Function:	~FFileReader
// Description: N/A
// ----------------------------------------------------------------
FFileReader::~FFileReader()
{
	Close();
}

// ----------------------------------------------------------------
// Function:	Open
// Description: N/A
// ----------------------------------------------------------------
bool FFileReader::Open(const FString& Filename)
{
	Close();

	// Compute hash values
	FString Source = Filename;
	Source.MakeLowerCase();

	m_Filename = Filename;
	m_SourceHash = FHash32(Source);
	m_FormatHash = FHash32(GetFormatFromFilename(Source));

	// Open file
	m_hFile = FFileSystem::FileOpen(Filename.GetPtr(), FFileSystem::FILE_OPEN_READ);

	if (m_hFile == F_FILE_INVALID_HANDLE)
		return false;

	FFileSystem::FileSeekEnd(m_hFile, 0);
	m_Size = FFileSystem::FilePosition(m_hFile);
	FFileSystem::FileSeekBegin(m_hFile, 0);

	return true;
}

// ----------------------------------------------------------------
// Function:	Close
// Description: N/A
// ----------------------------------------------------------------
void FFileReader::Close()
{
	if (m_hFile != F_FILE_INVALID_HANDLE)
	{
		FFileSystem::FileClose(m_hFile);
		m_hFile = F_FILE_INVALID_HANDLE;
	}

	m_Size = 0;
	m_Filename = "";
}

// ----------------------------------------------------------------
// Function:	Read
// Description: N/A
// ----------------------------------------------------------------
fint FFileReader::Read(void* pDest, fint nBytes)
{
	F_ASSERT(IsReady());
	return FFileSystem::FileRead(m_hFile, pDest, nBytes);
}

// ----------------------------------------------------------------
// Function:	Seek
// Description: N/A
// ----------------------------------------------------------------
void FFileReader::Seek(FSeekOrigin Origin, fint Offset)
{
	F_ASSERT(IsReady());

	if (Origin == F_SEEK_BEGIN)
		FFileSystem::FileSeekBegin(m_hFile, Offset);
	else if (Origin == F_SEEK_END)
		FFileSystem::FileSeekEnd(m_hFile, Offset);
	else /*if (Origin == S_CURRENT)*/
		FFileSystem::FileSeekCurrent(m_hFile, Offset);
}

// ----------------------------------------------------------------
// Function:	IsReady
// Description: N/A
// ----------------------------------------------------------------
bool FFileReader::IsReady() const
{
	return m_hFile != F_FILE_INVALID_HANDLE;
}

// ----------------------------------------------------------------
// Function:	GetSize
// Description: N/A
// ----------------------------------------------------------------
fint FFileReader::GetSize() const
{
	return m_Size;
}

// ----------------------------------------------------------------
// Function:	GetPosition
// Description: N/A
// ----------------------------------------------------------------
fint FFileReader::GetPosition() const
{
	F_ASSERT(IsReady());
	return FFileSystem::FilePosition(m_hFile);
}

// ----------------------------------------------------------------
// Function:	GetDebugName
// Description: N/A
// ----------------------------------------------------------------
FStaticString FFileReader::GetDebugName() const
{
	return m_Filename.GetPtr();
}

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

// ----------------------------------------------------------------
// Function:	FBlockFileReader
// Description: N/A
// ----------------------------------------------------------------
FBlockFileReader::FBlockFileReader() : FBlockReader(m_File)
{
}

// ----------------------------------------------------------------
// Function:	FBlockFileReader
// Description: N/A
// ----------------------------------------------------------------
FBlockFileReader::FBlockFileReader(const FString& Filename) : FBlockReader(m_File)
{
	Open(Filename);
}

// ----------------------------------------------------------------
// Function:	Open
// Description: N/A
// ----------------------------------------------------------------
bool FBlockFileReader::Open(const FString& Filename)
{
	return m_File.Open(Filename);
}

// ----------------------------------------------------------------
// Function:	Close
// Description: N/A
// ----------------------------------------------------------------
void FBlockFileReader::Close()
{
	m_File.Close();
}

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

// ----------------------------------------------------------------
// Function:	FFileWriter
// Description: N/A
// ----------------------------------------------------------------
FFileWriter::FFileWriter() : m_hFile(F_FILE_INVALID_HANDLE)
{
}

// ----------------------------------------------------------------
// Function:	FFileWriter
// Description: N/A
// ----------------------------------------------------------------
FFileWriter::FFileWriter(const char* pFilename) : m_hFile(F_FILE_INVALID_HANDLE)
{
	Open(pFilename);
}

// ----------------------------------------------------------------
// Function:	FFileWriter
// Description: N/A
// ----------------------------------------------------------------
FFileWriter::FFileWriter(const FString& Filename) : m_hFile(F_FILE_INVALID_HANDLE)
{
	Open(Filename);
}

// ----------------------------------------------------------------
// Function:	~FFileWriter
// Description: N/A
// ----------------------------------------------------------------
FFileWriter::~FFileWriter()
{
	Close();
}

// ----------------------------------------------------------------
// Function:	Open
// Description: N/A
// ----------------------------------------------------------------
bool FFileWriter::Open(const FString& Filename)
{
	Close();

	m_hFile = FFileSystem::FileOpen(Filename.GetPtr(), FFileSystem::FILE_OPEN_WRITE);
	
	return m_hFile != F_FILE_INVALID_HANDLE;
}

// ----------------------------------------------------------------
// Function:	Close
// Description: N/A
// ----------------------------------------------------------------
void FFileWriter::Close()
{
	if (m_hFile != F_FILE_INVALID_HANDLE)
	{
		FFileSystem::FileClose(m_hFile);
		m_hFile = F_FILE_INVALID_HANDLE;
	}
}

// ----------------------------------------------------------------
// Function:	Write
// Description: N/A
// ----------------------------------------------------------------
fint FFileWriter::Write(const void* pSrc, fint nBytes)
{
	F_ASSERT(IsReady());
	return FFileSystem::FileWrite(m_hFile, pSrc, nBytes);
}

// ----------------------------------------------------------------
// Function:	Seek
// Description: N/A
// ----------------------------------------------------------------
void FFileWriter::Seek(FSeekOrigin Origin, fint Offset)
{
	F_ASSERT(IsReady());

	if (Origin == F_SEEK_BEGIN)
		FFileSystem::FileSeekBegin(m_hFile, Offset);
	else if (Origin == F_SEEK_END)
		FFileSystem::FileSeekEnd(m_hFile, Offset);
	else /*if (Origin == S_CURRENT)*/
		FFileSystem::FileSeekCurrent(m_hFile, Offset);
}

// ----------------------------------------------------------------
// Function:	Flush
// Description: N/A
// ----------------------------------------------------------------
void FFileWriter::Flush()
{
	if (m_hFile != F_FILE_INVALID_HANDLE)
		FFileSystem::FileFlush(m_hFile);
}

// ----------------------------------------------------------------
// Function:	IsReady
// Description: N/A
// ----------------------------------------------------------------
bool FFileWriter::IsReady() const
{
	return m_hFile != F_FILE_INVALID_HANDLE;
}

// ----------------------------------------------------------------
// Function:	GetPosition
// Description: N/A
// ----------------------------------------------------------------
fint FFileWriter::GetPosition() const
{
	F_ASSERT(IsReady());
	return FFileSystem::FilePosition(m_hFile);
}

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

// ----------------------------------------------------------------
// Function:	FBlockFileWriter
// Description: N/A
// ----------------------------------------------------------------
FBlockFileWriter::FBlockFileWriter() : FBlockWriter(m_File)
{
}

// ----------------------------------------------------------------
// Function:	FBlockFileWriter
// Description: N/A
// ----------------------------------------------------------------
FBlockFileWriter::FBlockFileWriter(const FString& Filename) : FBlockWriter(m_File)
{
	Open(Filename);
}

// ----------------------------------------------------------------
// Function:	~FBlockFileWriter
// Description: N/A
// ----------------------------------------------------------------
FBlockFileWriter::~FBlockFileWriter()
{
	Flush();
	Close();
}

// ----------------------------------------------------------------
// Function:	Open
// Description: N/A
// ----------------------------------------------------------------
bool FBlockFileWriter::Open(const FString& Filename)
{
	return m_File.Open(Filename);
}

// ----------------------------------------------------------------
// Function:	Close
// Description: N/A
// ----------------------------------------------------------------
void FBlockFileWriter::Close()
{
	m_File.Close();
}

#ifdef F_COMPILER_CL
#	undef ftell
#	undef fseek
#endif
