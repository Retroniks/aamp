// ----------------------------------------------------------------
// File: file.cpp
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#include <stdio.h>
#include <framework/base/hash.h>
#include <framework/base/libc.h>
#include <framework/base/adt/string.h>
#include <framework/base/adt/path.h>
#include "file.h"

#ifdef F_DISALLOW_COPY_AND_ASSIGN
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
FFileReader::FFileReader() : m_pHandle(nullptr), m_Size(0)
{
}

// ----------------------------------------------------------------
// Function:	FFileReader
// Description: N/A
// ----------------------------------------------------------------
FFileReader::FFileReader(const char* pFilename) : m_pHandle(nullptr), m_Size(0), m_SourceHash(0), m_FormatHash(0)
{
	Open(pFilename);
}

// ----------------------------------------------------------------
// Function:	FFileReader
// Description: N/A
// ----------------------------------------------------------------
FFileReader::FFileReader(const FString& Filename) : m_pHandle(nullptr), m_Size(0), m_SourceHash(0), m_FormatHash(0)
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
	Source.ToLowerCase();

	m_Filename = Filename;
	m_SourceHash = FHash32(Source);
	m_FormatHash = FHash32(GetFormatFromFilename(Source));

	// Open file
	m_pHandle = fopen(Filename.GetPtr(), "rb");

	if (m_pHandle == nullptr)
		return false;

	fseek((FILE*)m_pHandle, 0, SEEK_END);
	m_Size = ftell((FILE*)m_pHandle);
	fseek((FILE*)m_pHandle, 0, SEEK_SET);

	return true;
}

// ----------------------------------------------------------------
// Function:	Close
// Description: N/A
// ----------------------------------------------------------------
void FFileReader::Close()
{
	if (m_pHandle)
		fclose((FILE*)m_pHandle);

	m_Size = 0;
	m_pHandle = nullptr;
	m_Filename = "";
}

// ----------------------------------------------------------------
// Function:	Read
// Description: N/A
// ----------------------------------------------------------------
fint FFileReader::Read(void* pDest, fint nBytes)
{
	F_ASSERT(IsReady());
	return fread(pDest, 1, (size_t)nBytes, (FILE*)m_pHandle);
}

// ----------------------------------------------------------------
// Function:	Seek
// Description: N/A
// ----------------------------------------------------------------
void FFileReader::Seek(FSeekOrigin Origin, fint Offset)
{
	F_ASSERT(IsReady());

	if (Origin == F_SEEK_SET)
		fseek((FILE*)m_pHandle, (size_t)Offset, SEEK_SET);
	else /*if (Origin == S_CURRENT)*/
		fseek((FILE*)m_pHandle, (size_t)Offset, SEEK_CUR);
}

// ----------------------------------------------------------------
// Function:	IsReady
// Description: N/A
// ----------------------------------------------------------------
bool FFileReader::IsReady() const
{
	return m_pHandle != nullptr;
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
	return ftell((FILE*)m_pHandle);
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
FFileWriter::FFileWriter() : m_pHandle(nullptr)
{
}

// ----------------------------------------------------------------
// Function:	FFileWriter
// Description: N/A
// ----------------------------------------------------------------
FFileWriter::FFileWriter(const char* pFilename) : m_pHandle(nullptr)
{
	Open(pFilename);
}

// ----------------------------------------------------------------
// Function:	FFileWriter
// Description: N/A
// ----------------------------------------------------------------
FFileWriter::FFileWriter(const FString& Filename) : m_pHandle(nullptr)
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

	m_pHandle = fopen(Filename.GetPtr(), "wb");
	
	return m_pHandle != nullptr;
}

// ----------------------------------------------------------------
// Function:	Write
// Description: N/A
// ----------------------------------------------------------------
fint FFileWriter::Write(const void* pSrc, fint nBytes)
{
	F_ASSERT(IsReady());
	return fwrite(pSrc, 1, (size_t)nBytes, (FILE*)m_pHandle);
}

// ----------------------------------------------------------------
// Function:	Close
// Description: N/A
// ----------------------------------------------------------------
void FFileWriter::Close()
{
	if (m_pHandle)
	{
		fclose((FILE*)m_pHandle);
		m_pHandle = nullptr;
	}
}

// ----------------------------------------------------------------
// Function:	IsReady
// Description: N/A
// ----------------------------------------------------------------
bool FFileWriter::IsReady() const
{
	return m_pHandle != nullptr;
}

// ----------------------------------------------------------------
// Function:	GetPosition
// Description: N/A
// ----------------------------------------------------------------
fint FFileWriter::GetPosition() const
{
	F_ASSERT(IsReady());
	return ftell((FILE*)m_pHandle);
}

// ----------------------------------------------------------------
// Function:	Flush
// Description: N/A
// ----------------------------------------------------------------
void FFileWriter::Flush()
{
	if (m_pHandle)
		fflush((FILE*)m_pHandle);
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
