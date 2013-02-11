// ----------------------------------------------------------------
// File: stream.cpp
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#include <framework/base/hash.h>
#include <framework/base/libc.h>
#include "stream.h"

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
// FInputStream
//

// ----------------------------------------------------------------
// Function:	IsEOF
// Description: N/A
// ----------------------------------------------------------------
bool FInputStream::IsEOF() const
{
	return GetPosition() >= GetSize();
}

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
// FInputStream
//

// ----------------------------------------------------------------
// Function:	operator <<
// Description: N/A
// ----------------------------------------------------------------
FOutputStream& operator << (FOutputStream& s, const char* v)
{
	uint16 Length = FStringTools::Length(v);

	s << Length;
	s.Write(v, Length);

	return s;
}

// ----------------------------------------------------------------
// Function:	operator<<
// Description: N/A
// ----------------------------------------------------------------
FOutputStream& operator << (FOutputStream& rOut, FInputStream& rIn)
{
	if (rOut.IsReady() && rIn.IsReady())
	{
		// Byte transfer, insane overhead
		uint8 Byte;
		while (!rIn.IsEOF())
		{
			rIn >> Byte;
			rOut << Byte;
		}
	}

	return rOut;
}

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
// FBlockReader
//

// ----------------------------------------------------------------
// Function:	FBlockReader
// Description: N/A
// ----------------------------------------------------------------
FBlockReader::FBlockReader(FInputStream& rStream, int BufferSize) :
	FInputStreamChain(rStream),	m_BufferSize(BufferSize), m_BufferLeft(0)
{
	m_pBuffer = FNew int8 [m_BufferSize];
	m_pBufferEnd = nullptr;
}

// ----------------------------------------------------------------
// Function:	~FBlockReader
// Description: N/A
// ----------------------------------------------------------------
FBlockReader::~FBlockReader()
{
	F_SAFEARRAYDELETE(m_pBuffer);
}

// ----------------------------------------------------------------
// Function:	Read
// Description: N/A
// ----------------------------------------------------------------
fint FBlockReader::Read(void* pDest, fint nBytes)
{
	if (m_BufferLeft >= nBytes)
	{
		FMemCopy(pDest, m_pBufferEnd - m_BufferLeft, (int)nBytes);
		m_BufferLeft -= (int)nBytes;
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
		m_BufferLeft = (int)FInputStreamChain::Read(m_pBuffer, m_BufferSize);
		m_pBufferEnd = m_pBuffer + m_BufferLeft;

		// Copy
		int nBytesToCopy = FMin((int)nBytes, m_BufferLeft);
		FMemCopy((int8*)pDest + nBytesRead, m_pBuffer, nBytesToCopy);

		nBytes -= nBytesToCopy;
		nBytesRead += nBytesToCopy;
		m_BufferLeft -= nBytesToCopy;
	}

	return nBytesRead;
}

// ----------------------------------------------------------------
// Function:	Seek
// Description: N/A
// ----------------------------------------------------------------
void FBlockReader::Seek(FSeekOrigin Origin, fint Offset)
{
	if (Origin == F_SEEK_SET)
		FInputStreamChain::Seek(F_SEEK_SET, Offset);
	else /*if (Origin == S_OFFSET)*/
		FInputStreamChain::Seek(F_SEEK_SET, GetPosition() + Offset);

	// Flush
	m_BufferLeft = 0;
}

// ----------------------------------------------------------------
// Function:	IsEOF
// Description: N/A
// ----------------------------------------------------------------
bool FBlockReader::IsEOF() const
{
	return m_BufferLeft == 0 && FInputStreamChain::IsEOF();
}

// ----------------------------------------------------------------
// Function:	GetPosition
// Description: N/A
// ----------------------------------------------------------------
fint FBlockReader::GetPosition() const
{
	return FInputStreamChain::GetPosition() - m_BufferLeft;
}

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
// FBlockWriter
//

// ----------------------------------------------------------------
// Function:	FBlockWriter
// Description: N/A
// ----------------------------------------------------------------
FBlockWriter::FBlockWriter(FOutputStream& rStream, int BufferSize) :
	FOutputStreamChain(rStream), m_BufferSize(BufferSize), m_BufferPos(0)
{
	m_pBuffer = FNew int8 [m_BufferSize];
}

// ----------------------------------------------------------------
// Function:	~FBlockWriter
// Description: N/A
// ----------------------------------------------------------------
FBlockWriter::~FBlockWriter()
{
	InternalFlush();

	F_SAFEARRAYDELETE(m_pBuffer);
}

// ----------------------------------------------------------------
// Function:	Write
// Description: N/A
// ----------------------------------------------------------------
fint FBlockWriter::Write(const void* pSrc, fint nBytes)
{
	if (nBytes > m_BufferSize)
	{
		InternalFlush();
		return FOutputStreamChain::Write(pSrc, nBytes);
	}
	else
	{
		if (m_BufferPos + nBytes > m_BufferSize)
			InternalFlush();

		FMemCopy(m_pBuffer + m_BufferPos, pSrc, (int)nBytes);
		m_BufferPos += (int)nBytes;
	}

	return nBytes;
}

// ----------------------------------------------------------------
// Function:	InternalFlush
// Description: N/A
// ----------------------------------------------------------------
void FBlockWriter::InternalFlush()
{
	if (m_BufferPos > 0)
	{
		FOutputStreamChain::Write(m_pBuffer, m_BufferPos);
		m_BufferPos = 0;
	}
}

// ----------------------------------------------------------------
// Function:	Flush
// Description: N/A
// ----------------------------------------------------------------
void FBlockWriter::Flush()
{
	InternalFlush();
	FOutputStreamChain::Flush();
}

// ----------------------------------------------------------------
// Function:	GetPosition
// Description: N/A
// ----------------------------------------------------------------
fint FBlockWriter::GetPosition() const
{
	return FOutputStreamChain::GetPosition() + m_BufferPos;
}

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
// FBitReader
//

// ----------------------------------------------------------------
// Function:	FBitReader
// Description: N/A
// ----------------------------------------------------------------
FBitReader::FBitReader(FInputStream& rStream, uint8 nTrailBits) : FInputStreamChain(rStream), m_Byte(0), m_iBit(255), m_nTrailBits(nTrailBits)
{
	F_ASSERT(rStream.IsReady());
}

// ----------------------------------------------------------------
// Function:	Read
// Description: N/A
// ----------------------------------------------------------------
fint FBitReader::Read(void* pDest, fint nBytes)
{
	uint8* pBytes = (uint8*)pDest;
	fint nRead;

	for (nRead = 0; nRead < nBytes && !IsEOF(); nRead++)
		pBytes[nRead] = ReadByte();

	return nRead;
}

// ----------------------------------------------------------------
// Function:	ReadBit
// Description: N/A
// ----------------------------------------------------------------
int FBitReader::ReadBit()
{
	if (m_iBit >= 8)
	{
		F_ASSERT(!IsEOF());
		FInputStreamChain::Read(&m_Byte, 1);
		m_iBit = 0;
	}

	return (m_Byte & (1 << m_iBit++)) != 0;
}

// ----------------------------------------------------------------
// Function:	ReadByte
// Description: N/A
// ----------------------------------------------------------------
uint8 FBitReader::ReadByte()
{
	uint8 Byte = 0;

	for (int i = 0; i < 8; i++)
		Byte |= ReadBit() << i;

	return Byte;
}

// ----------------------------------------------------------------
// Function:	IsEOF
// Description: N/A
// ----------------------------------------------------------------
bool FBitReader::IsEOF() const
{
	return FInputStreamChain::IsEOF() && m_iBit >= 8-m_nTrailBits;
}

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
// FBitWriter
//

// ----------------------------------------------------------------
// Function:	FBitWriter
// Description: N/A
// ----------------------------------------------------------------
FBitWriter::FBitWriter()
	: m_iBit(255)
{
}

// ----------------------------------------------------------------
// Function:	Write
// Description: N/A
// ----------------------------------------------------------------
fint FBitWriter::Write(const void* pSrc, fint nBytes)
{
	uint8* pBytes = (uint8*)pSrc;
	for (int i = 0; i < nBytes; i++)
		WriteByte(pBytes[i]);

	return nBytes;
}

// ----------------------------------------------------------------
// Function:	WriteBit
// Description: N/A
// ----------------------------------------------------------------
void FBitWriter::WriteBit(int Bit)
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

// ----------------------------------------------------------------
// Function:	WriteByte
// Description: N/A
// ----------------------------------------------------------------
void FBitWriter::WriteByte(uint8 Byte)
{
	for (int i = 0; i < 8; i++)
		WriteBit(Byte & (1<<i));
}

// ----------------------------------------------------------------
// Function:	Flush
// Description: N/A
// ----------------------------------------------------------------
void FBitWriter::Flush(FOutputStream& rStream, bool bWriteTrailBits)
{
	if (bWriteTrailBits)
		rStream.Write<uint8>(8 - m_iBit);

	rStream.Write(m_Bytes.GetPtr(), m_Bytes.GetLength());
}

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
// FMemoryReader
//

// ----------------------------------------------------------------
// Function:	FMemoryReader
// Description: N/A
// ----------------------------------------------------------------
FMemoryReader::FMemoryReader(const FMemoryWriter& Writer, const char* pFilename)
{
	m_Size = Writer.GetSize();
	m_pData = Writer.GetPtr();
	m_Position = 0;
	m_SourceHash = FHash32(pFilename);

	int Pos = FStringTools::Find(pFilename, '.');
	if (Pos != -1)
		m_FormatHash = FHash32(pFilename+Pos);
	else
		m_FormatHash = FHash32("");
}

// ----------------------------------------------------------------
// Function:	FMemoryReader
// Description: N/A
// ----------------------------------------------------------------
FMemoryReader::FMemoryReader(const void* pData, int Size, const char* pFilename)
{
	m_Size = Size;
	m_pData = (const uint8*)pData;
	m_Position = 0;
	m_SourceHash = FHash32(pFilename);

	int Pos = FStringTools::Find(pFilename, '.');
	if (Pos != -1)
		m_FormatHash = FHash32(pFilename+Pos);
	else
		m_FormatHash = FHash32("");
}

// ----------------------------------------------------------------
// Function:	~FMemoryReader
// Description: N/A
// ----------------------------------------------------------------
FMemoryReader::~FMemoryReader()
{
}

// ----------------------------------------------------------------
// Function:	Read
// Description: N/A
// ----------------------------------------------------------------
fint FMemoryReader::Read(void* pDest, fint nBytes)
{
	fint Left = m_Size - m_Position;
	F_ASSERT(Left > 0);

	if (nBytes > Left)
		nBytes = Left;

	FMemCopy(pDest, m_pData + m_Position, (int)nBytes);
	m_Position += nBytes;

	return nBytes;
}

// ----------------------------------------------------------------
// Function:	Seek
// Description: N/A
// ----------------------------------------------------------------
void FMemoryReader::Seek(FSeekOrigin Origin, fint Offset)
{
	switch (Origin)
	{
		case F_SEEK_SET:
			m_Position = Offset;
			break;
		case F_SEEK_OFFSET:
			m_Position += Offset;
			break;
	}

	F_ASSERT(m_Position >= 0 && m_Position < m_Size);
}

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
// FMemoryWriter
//

// ----------------------------------------------------------------
// Function:	Write
// Description: N/A
// ----------------------------------------------------------------
fint FMemoryWriter::Write(const void* pSrc, fint nBytes)
{
	m_Bytes.Append((uint8*)pSrc, (int)nBytes);
	return nBytes;
}
