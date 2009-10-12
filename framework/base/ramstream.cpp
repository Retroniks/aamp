// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// File: ramstream.cpp
//
// Copyright (C) Markus Buretorp
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

#include <framework/base/libc.h>
#include <framework/base/hash.h>
#include "ramstream.h"

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	CRAMInputStream
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
NFramework::CRAMInputStream::CRAMInputStream(const void *pData, int Size, const char *pFilename)
{
	m_Size = Size;
	m_pData = (const int8*)pData;
	m_Position = 0;
	m_SourceHash = Hash32(pFilename);

	int Pos = StringFind(pFilename, '.');
	if (Pos != -1)
		m_FormatHash = Hash32(pFilename+Pos);
	else
		m_FormatHash = Hash32("");
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	~CRAMInputStream
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
NFramework::CRAMInputStream::~CRAMInputStream()
{
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	Read
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
int NFramework::CRAMInputStream::Read(void *pDest, int nBytes)
{
	int Left = m_Size - m_Position;

	if (nBytes > Left)
		nBytes = Left;

	MemCopy(pDest, m_pData + m_Position, nBytes);
	m_Position += nBytes;

	return nBytes;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	Seek
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void NFramework::CRAMInputStream::Seek(ESeekOrigin Origin, int Offset)
{
	switch (Origin)
	{
		case S_SET:
			m_Position = Offset;
			break;
		case S_CURRENT:
			m_Position += Offset;
			break;
	}

	F_ASSERT(m_Position >= 0 && m_Position < m_Size);
}
