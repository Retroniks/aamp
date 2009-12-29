// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// File: stream.cpp
//
// Copyright (C) Markus Buretorp
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

#include "hash.h"
#include "stream.h"

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
// CInputStream
//

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	IsEOF
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
bool NFramework::CInputStream::IsEOF() const
{
	return GetPosition() >= GetSize();
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	Pipe
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void NFramework::CInputStream::Pipe(COutputStream &rOut)
{
	if (IsReady() && rOut.IsReady())
	{
		uint8 Byte;

		while (!IsEOF())
		{
			*this >> Byte;
			rOut << Byte;
		}
	}
}

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
// CBlockReader
//

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	CBlockReader
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
NFramework::CBlockReader::CBlockReader(CInputStream &rStream, int BufferSize) :
	m_rStream(rStream),	m_BufferSize(BufferSize), m_BufferLeft(0)
{
	m_pBuffer = new int8 [m_BufferSize];
	m_pBufferEnd = 0x0;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	~CBlockReader
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
NFramework::CBlockReader::~CBlockReader()
{
	F_SAFEARRAYDELETE(m_pBuffer);
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	Read
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
int NFramework::CBlockReader::Read(void *pDest, int nBytes)
{
	if (m_BufferLeft >= nBytes)
	{
		MemCopy(pDest, m_pBufferEnd - m_BufferLeft, nBytes);
		m_BufferLeft -= nBytes;
		return nBytes;
	}

	if (m_BufferLeft > 0)
	{
		// Copy remaining bytes
		MemCopy(pDest, m_pBufferEnd - m_BufferLeft, m_BufferLeft);
		nBytes -= m_BufferLeft;
	}

	int nBytesRead = m_BufferLeft;

	while (nBytes > 0 && !m_rStream.IsEOF())
	{
		// Fill buffer
		m_BufferLeft = m_rStream.Read(m_pBuffer, m_BufferSize);
		m_pBufferEnd = m_pBuffer + m_BufferLeft;

		// Copy
		int nBytesToCopy = Min(nBytes, m_BufferLeft);
		MemCopy((int8*)pDest + nBytesRead, m_pBuffer, nBytesToCopy);

		nBytes -= nBytesToCopy;
		nBytesRead += nBytesToCopy;
		m_BufferLeft -= nBytesToCopy;
	}

	return nBytesRead;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	Seek
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void NFramework::CBlockReader::Seek(ESeekOrigin Origin, int Offset)
{
	if (Origin == S_SET)
		m_rStream.Seek(S_SET, Offset);
	else /*if (Origin == S_OFFSET)*/
		m_rStream.Seek(S_SET, GetPosition() + Offset);

	// Flush
	m_BufferLeft = 0;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	IsReady
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
bool NFramework::CBlockReader::IsReady() const
{
	return m_rStream.IsReady();
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	IsEOF
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
bool NFramework::CBlockReader::IsEOF() const
{
	return m_BufferLeft == 0 && m_rStream.IsEOF();
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	GetSize
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
int NFramework::CBlockReader::GetSize() const
{
	return m_rStream.GetSize();
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	GetPosition
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
int NFramework::CBlockReader::GetPosition() const
{
	return m_rStream.GetPosition() - m_BufferLeft;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	GetSourceHash
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
int32 NFramework::CBlockReader::GetSourceHash() const
{
	return m_rStream.GetSourceHash();
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	GetFormatHash
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
int32 NFramework::CBlockReader::GetFormatHash() const
{
	return m_rStream.GetFormatHash();
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	GetDebugName
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
NFramework::CStaticString NFramework::CBlockReader::GetDebugName() const
{
	return m_rStream.GetDebugName();
}

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
// CBitReader
//

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	ReadBit
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
bool NFramework::CBitReader::ReadBit()
{
	if (m_iBit >= 8)
	{
		F_ASSERT(!m_rStream.IsEOF());
		m_rStream.Read(m_Byte);
	}

	return (m_Byte & (1 << m_iBit)) != 0;
}

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
// CMemoryReader
//

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	CMemoryReader
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
NFramework::CMemoryReader::CMemoryReader(const void *pData, int Size, const char *pFilename)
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
// Function:	~CMemoryReader
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
NFramework::CMemoryReader::~CMemoryReader()
{
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	Read
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
int NFramework::CMemoryReader::Read(void *pDest, int nBytes)
{
	int Left = m_Size - m_Position;
	F_ASSERT(Left > 0);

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
void NFramework::CMemoryReader::Seek(ESeekOrigin Origin, int Offset)
{
	switch (Origin)
	{
	case S_SET:
		m_Position = Offset;
		break;
	case S_OFFSET:
		m_Position += Offset;
		break;
	}

	F_ASSERT(m_Position >= 0 && m_Position < m_Size);
}

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
// CMemoryWriter
//

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	Write
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
int NFramework::CMemoryWriter::Write(const void *pSrc, int nBytes)
{
	m_Mem.Append((uint8*)pSrc, nBytes);
	return nBytes;
}