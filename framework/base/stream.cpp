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
	CInputStreamChain(rStream),	m_BufferSize(BufferSize), m_BufferLeft(0)
{
	m_pBuffer = FNew int8 [m_BufferSize];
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
		FMemCopy(pDest, m_pBufferEnd - m_BufferLeft, nBytes);
		m_BufferLeft -= nBytes;
		return nBytes;
	}

	if (m_BufferLeft > 0)
	{
		// Copy remaining bytes
		FMemCopy(pDest, m_pBufferEnd - m_BufferLeft, m_BufferLeft);
		nBytes -= m_BufferLeft;
	}

	int nBytesRead = m_BufferLeft;

	while (nBytes > 0 && !IsEOF())
	{
		// Fill buffer
		m_BufferLeft = CInputStreamChain::Read(m_pBuffer, m_BufferSize);
		m_pBufferEnd = m_pBuffer + m_BufferLeft;

		// Copy
		int nBytesToCopy = Min(nBytes, m_BufferLeft);
		FMemCopy((int8*)pDest + nBytesRead, m_pBuffer, nBytesToCopy);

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
		CInputStreamChain::Seek(S_SET, Offset);
	else /*if (Origin == S_OFFSET)*/
		CInputStreamChain::Seek(S_SET, GetPosition() + Offset);

	// Flush
	m_BufferLeft = 0;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	IsEOF
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
bool NFramework::CBlockReader::IsEOF() const
{
	return m_BufferLeft == 0 && CInputStreamChain::IsEOF();
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	GetPosition
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
int NFramework::CBlockReader::GetPosition() const
{
	return CInputStreamChain::GetPosition() - m_BufferLeft;
}

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
// CBitReader
//

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	CBitReader
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
NFramework::CBitReader::CBitReader(CInputStream &rStream, uint8 nTrailBits) : CInputStreamChain(rStream), m_Byte(0), m_iBit(255), m_nTrailBits(nTrailBits)
{
	F_ASSERT(rStream.IsReady());
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	Read
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
int NFramework::CBitReader::Read(void *pDest, int nBytes)
{
	uint8 *pBytes = (uint8*)pDest;
	int nRead;

	for (nRead = 0; nRead < nBytes && !IsEOF(); nRead++)
		pBytes[nRead] = ReadByte();

	return nRead;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	ReadBit
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
int NFramework::CBitReader::ReadBit()
{
	if (m_iBit >= 8)
	{
		F_ASSERT(!IsEOF());
		CInputStreamChain::Read(&m_Byte, 1);
		m_iBit = 0;
	}

	return (m_Byte & (1 << m_iBit++)) != 0;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	ReadByte
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
uint8 NFramework::CBitReader::ReadByte()
{
	uint8 Byte = 0;

	for (int i = 0; i < 8; i++)
		Byte |= ReadBit() << i;

	return Byte;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	IsEOF
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
bool NFramework::CBitReader::IsEOF() const
{
	return CInputStreamChain::IsEOF() && m_iBit >= 8-m_nTrailBits;
}

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
// CBitWriter
//

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	CBitWriter
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
NFramework::CBitWriter::CBitWriter()
: m_iBit(255)
{
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	Write
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
int NFramework::CBitWriter::Write(const void *pSrc, int nBytes)
{
	uint8 *pBytes = (uint8*)pSrc;
	for (int i = 0; i < nBytes; i++)
		WriteByte(pBytes[i]);

	return nBytes;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	WriteBit
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void NFramework::CBitWriter::WriteBit(int Bit)
{
	if (m_iBit >= 8)
	{
		m_Bytes.PushBack(0);
		m_iBit = 0;
	}

	if (Bit)
		m_Bytes.GetLast() |= 1 << m_iBit;

	m_iBit++;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	WriteByte
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void NFramework::CBitWriter::WriteByte(uint8 Byte)
{
	for (int i = 0; i < 8; i++)
		WriteBit(Byte & (1<<i));
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	Flush
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void NFramework::CBitWriter::Flush(COutputStream &rStream, bool bWriteTrailBits)
{
	if (bWriteTrailBits)
		rStream.Write<uint8>(8 - m_iBit);

	rStream.Write(m_Bytes.GetPtr(), m_Bytes.GetSize());
}

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
// CMemoryReader
//

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	CMemoryReader
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
NFramework::CMemoryReader::CMemoryReader(const CMemoryWriter &Writer, const char *pFilename)
{
	m_Size = Writer.GetSize();
	m_pData = Writer.GetPtr();
	m_Position = 0;
	m_SourceHash = Hash32(pFilename);

	int Pos = FStringFind(pFilename, '.');
	if (Pos != -1)
		m_FormatHash = Hash32(pFilename+Pos);
	else
		m_FormatHash = Hash32("");
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	CMemoryReader
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
NFramework::CMemoryReader::CMemoryReader(const void *pData, int Size, const char *pFilename)
{
	m_Size = Size;
	m_pData = (const uint8*)pData;
	m_Position = 0;
	m_SourceHash = Hash32(pFilename);

	int Pos = FStringFind(pFilename, '.');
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

	FMemCopy(pDest, m_pData + m_Position, nBytes);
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