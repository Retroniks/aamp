// ----------------------------------------------------------------
// File: file.cpp
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#include <cctype>
#include <cstdio>
#include <cstring>
#include "file.h"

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
NFramework::CFileReader::CFileReader(const char *pFilename) : m_pHandle(0x0), m_Size(0)
{
	m_Format[0] = 0;

	Open(pFilename);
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

	m_pHandle = fopen(pFilename, "rb");

	if (m_pHandle == 0x0)
		return false;

	fseek((FILE*)m_pHandle, 0, SEEK_END);
	m_Size = ftell((FILE*)m_pHandle);
	fseek((FILE*)m_pHandle, 0, SEEK_SET);

	GetFormatFromFilename(pFilename);

	return true;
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
}

// ----------------------------------------------------------------
// Name:		Read
// Description: None
// ----------------------------------------------------------------
int NFramework::CFileReader::Read(void *pDest, int NumBytes)
{
	return fread(pDest, 1, NumBytes, (FILE*)m_pHandle);
}

// ----------------------------------------------------------------
// Name:		Seek
// Description: None
// ----------------------------------------------------------------
void NFramework::CFileReader::Seek(ESeekOrigin Origin, int Offset)
{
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
	return feof((FILE*)m_pHandle) != 0;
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
	return ftell((FILE*)m_pHandle);
}

// ----------------------------------------------------------------
// Name:		GetExtension
// Description: None
// ----------------------------------------------------------------
NFramework::CStaticString NFramework::CFileReader::GetDataFormat() const
{
	return m_Format;
}

// ----------------------------------------------------------------
// Name:		GetExtFromFilename
// Description: None
// ----------------------------------------------------------------
void NFramework::CFileReader::GetFormatFromFilename(const char *pFilename)
{
	const char *pFileExt = NULL;

	while (*pFilename != 0)
	{
		if (*pFilename == '.')
			pFileExt = pFilename+1;

		pFilename++;
	}

	const int MaxLength = sizeof(m_Format);

	strncpy(m_Format, pFileExt, MaxLength-1);

	m_Format[MaxLength-1] = 0;

	for (int i = 0; i < MaxLength; i++)
		m_Format[i] = tolower(m_Format[i]);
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
// Name:		Open
// Description: None
// ----------------------------------------------------------------
bool NFramework::CBufferedFileReader::Open(const char *pFilename)
{
	return m_File.Open(pFilename);
}

// ----------------------------------------------------------------
// Name:		Close
// Description: None
// ----------------------------------------------------------------
void NFramework::CBufferedFileReader::Close()
{
	m_File.Close();
}
