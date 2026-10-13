// ----------------------------------------------------------------
// File: memorystream.cpp
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#include <framework/base/memory/memory.h>
#include "memorystream.h"

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
// FMemoryReader
//

// ----------------------------------------------------------------
// Function:	FMemoryReader
// Description:	N/A
// ----------------------------------------------------------------
FMemoryReader::FMemoryReader(const FMemoryWriter& Writer, const char* pFilename)
{
	m_Size = Writer.GetSize();
	m_pData = Writer.GetPtr();
	m_Position = 0;
	m_FormatHash = GetFormatFromFilename(pFilename);
}

// ----------------------------------------------------------------
// Function:	FMemoryReader
// Description:	N/A
// ----------------------------------------------------------------
FMemoryReader::FMemoryReader(const void* pData, fint Size, const char* pFilename)
{
	m_Size = Size;
	m_pData = (const uint8*)pData;
	m_Position = 0;
	m_FormatHash = GetFormatFromFilename(pFilename);
}

// ----------------------------------------------------------------
// Function:	~FMemoryReader
// Description:	N/A
// ----------------------------------------------------------------
FMemoryReader::~FMemoryReader()
{
}

// ----------------------------------------------------------------
// Function:	Read
// Description:	N/A
// ----------------------------------------------------------------
fint FMemoryReader::Read(void* pDest, fint nBytes)
{
	const fint nBytesLeft = FMax(m_Size - m_Position, fint(0));
	if (nBytes > nBytesLeft)
		nBytes = nBytesLeft;

	FMemory::Copy(pDest, m_pData + m_Position, (int)nBytes);
	m_Position += nBytes;

	return nBytes;
}

// ----------------------------------------------------------------
// Function:	Seek
// Description:	N/A
// ----------------------------------------------------------------
bool FMemoryReader::Seek(FSeekOrigin Origin, fint Offset)
{
	switch (Origin)
	{
		case FSeekOrigin::BEGIN:
			m_Position = Offset;
			break;
		case FSeekOrigin::END:
			m_Position = m_Size + Offset;
			break;
		case FSeekOrigin::CURRENT:
			m_Position += Offset;
			break;
	}

	return m_Position >= 0 && m_Position <= m_Size;
}

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
// FMemoryWriter
//

// ----------------------------------------------------------------
// Function:	Clear
// Description:	N/A
// ----------------------------------------------------------------
void FMemoryWriter::Clear()
{
	m_Position = 0;
	m_Bytes.Clear();
}

// ----------------------------------------------------------------
// Function:	Reserve
// Description:	N/A
// ----------------------------------------------------------------
void FMemoryWriter::Reserve(int Size)
{
	m_Bytes.Reserve(Size);
}

// ----------------------------------------------------------------
// Function:	Seek
// Description:	N/A
// ----------------------------------------------------------------
void FMemoryWriter::Seek(FSeekOrigin Origin, fint Offset)
{
	switch (Origin)
	{
	case FSeekOrigin::BEGIN:
		m_Position = (int)Offset;
		break;
	case FSeekOrigin::END:
		m_Position = m_Bytes.GetNum() + (int)Offset;
		break;
	case FSeekOrigin::CURRENT:
		m_Position += (int)Offset;
		break;
	}

	F_ASSERT(m_Position >= 0 && m_Position <= m_Bytes.GetNum());
}

// ----------------------------------------------------------------
// Function:	Write
// Description:	N/A
// ----------------------------------------------------------------
fint FMemoryWriter::Write(const void* pSrc, fint nBytes)
{
	if (m_Position < m_Bytes.GetNum())
	{
		for (int i = 0; i < nBytes; i++)
			m_Bytes.InsertAt(m_Position++, ((uint8*)pSrc)[i]);
	}
	else
	{
		m_Bytes.Append((uint8*)pSrc, (int)nBytes);
		m_Position += (uint32)nBytes;
	}

	return nBytes;
}
