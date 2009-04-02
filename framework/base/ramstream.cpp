// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// File: ramstream.cpp
//
// Copyright (C) Markus Buretorp
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

#include <framework/base/libc.h>
#include "ramstream.h"

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	CRAMInputStream
// Description: None
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
NFramework::CRAMInputStream::CRAMInputStream(const void *pData, int Size, const char *pFilename)
{
	m_Size = Size;
	m_pData = (const int8*)pData;
	m_pFormat = pFilename;
	m_Position = 0;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	~CRAMInputStream
// Description: None
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
NFramework::CRAMInputStream::~CRAMInputStream()
{
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	Read
// Description: None
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
int NFramework::CRAMInputStream::Read(void *pDest, int NumBytes)
{
	int Left = m_Size - m_Position;

	if (NumBytes > Left)
		NumBytes = Left;

	MemCopy(pDest, m_pData + m_Position, NumBytes);
	m_Position += NumBytes;

	return NumBytes;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	Seek
// Description: None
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

	FW_ASSERT(m_Position >= 0 && m_Position < m_Size);
}
