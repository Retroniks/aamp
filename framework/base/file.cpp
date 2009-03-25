// ----------------------------------------------------------------
// File: file.cpp
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#include <cctype>
#include <cstdio>
#include <cstring>
#include <framework/base/hash.h>
#include <framework/base/libc.h>
#include <framework/base/string.h>
#include <framework/base/filepath.h>
#include "file.h"

namespace
{
	// ----------------------------------------------------------------
	// Name:		GetFormatFromFilename
	// Description: None
	// ----------------------------------------------------------------
	void GetFormatFromFilename(const char *pFilename, char *pFormat, int MaxLength)
	{
		const char *pFileExt = 0x0;

		while (*pFilename != 0)
		{
			if (*pFilename == '.')
				pFileExt = pFilename+1;

			pFilename++;
		}

		if (pFileExt)
		{
			strncpy(pFormat, pFileExt, MaxLength-1);

			pFormat[MaxLength-1] = 0;

			for (int i = 0; i < MaxLength; i++)
				pFormat[i] = tolower(pFormat[i]);
		}
		else
			pFormat[0] = 0;
	}
}

// ----------------------------------------------------------------
// Name:		CFileReader
// Description: None
// ----------------------------------------------------------------
NFramework::CFileReader::CFileReader() : m_pHandle(0x0), m_Size(0)
{
	m_Format[0] = 0;
}

// ----------------------------------------------------------------
// Name:		CFileReader
// Description: None
// ----------------------------------------------------------------
NFramework::CFileReader::CFileReader(const char *pFilename) : m_Size(0), m_Hash(0), m_pHandle(0x0)
{
	m_Format[0] = 0;

	Open(pFilename);
}

// ----------------------------------------------------------------
// Name:		CFileReader
// Description: None
// ----------------------------------------------------------------
NFramework::CFileReader::CFileReader(const CString &Filename) : m_Size(0), m_Hash(0), m_pHandle(0x0)
{
	m_Format[0] = 0;

	Open(Filename);
}

// ----------------------------------------------------------------
// Name:		~CFileReader
// Description: None
// ----------------------------------------------------------------
NFramework::CFileReader::~CFileReader()
{
	Close();
}

// ----------------------------------------------------------------
// Name:		Open
// Description: None
// ----------------------------------------------------------------
bool NFramework::CFileReader::Open(const char *pFilename)
{
	Close();
	GetFormatFromFilename(pFilename, m_Format, sizeof (m_Format));

#ifndef CONF_RELEASE
	m_Filename = pFilename;
#endif

	m_Hash = NFramework::GetHash(pFilename); // Should be in lower case!
	m_pHandle = fopen(pFilename, "rb");

	if (m_pHandle == 0x0)
		return false;

	fseek((FILE*)m_pHandle, 0, SEEK_END);
	m_Size = ftell((FILE*)m_pHandle);
	fseek((FILE*)m_pHandle, 0, SEEK_SET);

return true;
}

// ----------------------------------------------------------------
// Name:		Open
// Description: None
// ----------------------------------------------------------------
bool NFramework::CFileReader::Open(const CString &Filename)
{
	return Open(Filename.GetPointer());
}

// ----------------------------------------------------------------
// Name:		Close
// Description: None
// ----------------------------------------------------------------
void NFramework::CFileReader::Close()
{
	if (m_pHandle)
		fclose((FILE*)m_pHandle);

	m_Size = 0;
	m_pHandle = 0x0;

#ifndef CONF_RELEASE
	m_Filename = "";
#endif
}

// ----------------------------------------------------------------
// Name:		Read
// Description: None
// ----------------------------------------------------------------
int NFramework::CFileReader::Read(void *pDest, int NumBytes)
{
	FW_ASSERT(IsReady());
	return fread(pDest, 1, NumBytes, (FILE*)m_pHandle);
}

// ----------------------------------------------------------------
// Name:		Seek
// Description: None
// ----------------------------------------------------------------
void NFramework::CFileReader::Seek(ESeekOrigin Origin, int Offset)
{
	FW_ASSERT(IsReady());

	if (Origin == S_SET)
		fseek((FILE*)m_pHandle, Offset, SEEK_SET);
	else /*if (Origin == S_CURRENT)*/
		fseek((FILE*)m_pHandle, Offset, SEEK_CUR);
}

// ----------------------------------------------------------------
// Name:		IsReady
// Description: None
// ----------------------------------------------------------------
bool NFramework::CFileReader::IsReady() const
{
	return m_pHandle != 0x0;
}

// ----------------------------------------------------------------
// Name:		IsEOF
// Description: None
// ----------------------------------------------------------------
bool NFramework::CFileReader::IsEOF() const
{
	FW_ASSERT(IsReady());
	//return feof((FILE*)m_pHandle) != 0;
	return GetPosition() >= m_Size;
}

// ----------------------------------------------------------------
// Name:		GetHash
// Description: None
// ----------------------------------------------------------------
int NFramework::CFileReader::GetHash() const
{
	return m_Hash;
}

// ----------------------------------------------------------------
// Name:		GetSize
// Description: None
// ----------------------------------------------------------------
int NFramework::CFileReader::GetSize() const
{
	return m_Size;
}

// ----------------------------------------------------------------
// Name:		GetPosition
// Description: None
// ----------------------------------------------------------------
int NFramework::CFileReader::GetPosition() const
{
	FW_ASSERT(IsReady());
	return ftell((FILE*)m_pHandle);
}

// ----------------------------------------------------------------
// Name:		GetFormat
// Description: None
// ----------------------------------------------------------------
NFramework::CStaticString NFramework::CFileReader::GetFormat() const
{
	return m_Format;
}

// ----------------------------------------------------------------
// Name:		GetDebugName
// Description: None
// ----------------------------------------------------------------
NFramework::CStaticString NFramework::CFileReader::GetDebugName() const
{
#ifndef CONF_RELEASE
	return m_Filename.GetPointer();
#else
	return "";
#endif
}

//////////////////////////////////////////////////////////////////////////

// ----------------------------------------------------------------
// Name:		CBufferedFileReader
// Description: None
// ----------------------------------------------------------------
NFramework::CBufferedFileReader::CBufferedFileReader() : CBufferedInputStream(m_File)
{
}

// ----------------------------------------------------------------
// Name:		CBufferedFileReader
// Description: None
// ----------------------------------------------------------------
NFramework::CBufferedFileReader::CBufferedFileReader(const char *pFilename) : CBufferedInputStream(m_File)
{
	Open(pFilename);
}

// ----------------------------------------------------------------
// Name:		CBufferedFileReader
// Description: None
// ----------------------------------------------------------------
NFramework::CBufferedFileReader::CBufferedFileReader(const CString &Filename) : CBufferedInputStream(m_File)
{
	Open(Filename);
}

// ----------------------------------------------------------------
// Name:		Open
// Description: None
// ----------------------------------------------------------------
bool NFramework::CBufferedFileReader::Open(const char *pFilename)
{
	return m_File.Open(pFilename);
}

// ----------------------------------------------------------------
// Name:		Open
// Description: None
// ----------------------------------------------------------------
bool NFramework::CBufferedFileReader::Open(const CString &Filename)
{
	return Open(Filename.GetPointer());
}

// ----------------------------------------------------------------
// Name:		Close
// Description: None
// ----------------------------------------------------------------
void NFramework::CBufferedFileReader::Close()
{
	m_File.Close();
}

//////////////////////////////////////////////////////////////////////////

// ----------------------------------------------------------------
// Name:		CFileWriter
// Description: None
// ----------------------------------------------------------------
NFramework::CFileWriter::CFileWriter() : m_pHandle(0x0)
{
	m_Format[0] = 0;
}

// ----------------------------------------------------------------
// Name:		CFileWriter
// Description: None
// ----------------------------------------------------------------
NFramework::CFileWriter::CFileWriter(const char *pFilename) : m_pHandle(0x0)
{
	m_Format[0] = 0;

	Open(pFilename);
}

// ----------------------------------------------------------------
// Name:		CFileWriter
// Description: None
// ----------------------------------------------------------------
NFramework::CFileWriter::CFileWriter(const CString &Filename) : m_pHandle(0x0)
{
	m_Format[0] = 0;

	Open(Filename);
}

// ----------------------------------------------------------------
// Name:		~CFileWriter
// Description: None
// ----------------------------------------------------------------
NFramework::CFileWriter::~CFileWriter()
{
	Close();
}

// ----------------------------------------------------------------
// Name:		Open
// Description: None
// ----------------------------------------------------------------
bool NFramework::CFileWriter::Open(const char *pFilename)
{
	Close();
	GetFormatFromFilename(pFilename, m_Format, sizeof (m_Format));

	m_pHandle = fopen(pFilename, "wb");
	return m_pHandle != 0x0;
}

// ----------------------------------------------------------------
// Name:		Open
// Description: None
// ----------------------------------------------------------------
bool NFramework::CFileWriter::Open(const CString &Filename)
{
	return Open(Filename.GetPointer());
}

// ----------------------------------------------------------------
// Name:		Write
// Description: None
// ----------------------------------------------------------------
int NFramework::CFileWriter::Write(const void *pSrc, int NumBytes)
{
 	FW_ASSERT(IsReady());
	return fwrite(pSrc, 1, NumBytes, (FILE*)m_pHandle);
}

// ----------------------------------------------------------------
// Name:		Write
// Description: None
// ----------------------------------------------------------------
int NFramework::CFileWriter::Write(const char *pString, bool WriteNullTermination)
{
	int Length = StringLength(pString) + (int)WriteNullTermination;
	return Write((const void*)pString, Length);
}

// ----------------------------------------------------------------
// Name:		Close
// Description: None
// ----------------------------------------------------------------
void NFramework::CFileWriter::Close()
{
	if (m_pHandle)
		fclose((FILE*)m_pHandle);
}

// ----------------------------------------------------------------
// Name:		IsReady
// Description: None
// ----------------------------------------------------------------
bool NFramework::CFileWriter::IsReady() const
{
	return m_pHandle != 0x0;
}

// ----------------------------------------------------------------
// Name:		GetPosition
// Description: None
// ----------------------------------------------------------------
int NFramework::CFileWriter::GetPosition() const
{
	FW_ASSERT(IsReady());
	return ftell((FILE*)m_pHandle);
}

// ----------------------------------------------------------------
// Name:		GetFormat
// Description: None
// ----------------------------------------------------------------
NFramework::CStaticString NFramework::CFileWriter::GetFormat() const
{
	return m_Format;
}
