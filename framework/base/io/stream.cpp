// ----------------------------------------------------------------
// File: stream.cpp
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#include <framework/base/hash/hash.h>
#include <framework/base/memory/memory.h>
#include <framework/base/container/string.h>
#include "stream.h"

const int STREAM_BUFFER_SIZE_READ	= F_KIBIBYTES(64);
const int STREAM_BUFFER_SIZE_WRITE	= F_KIBIBYTES(64);

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
// FReader
//

// ----------------------------------------------------------------
// Function:	IsEOF
// Description: N/A
// ----------------------------------------------------------------
bool FReader::IsEOF() const
{
	return GetPosition() >= GetSize();
}

// ----------------------------------------------------------------
// Function:	GetFormatFromFilename
// Description: N/A
// ----------------------------------------------------------------
uint32 FReader::GetFormatFromFilename(const char* pFilename)
{
	const int ExtensionPosition = FStringTools::FindReverse(pFilename, '.');
	if (ExtensionPosition == -1)
		return F_HASH32_EMPTYSTRING;

	FString Extension = pFilename + ExtensionPosition + 1;
	Extension.MakeLowerCase();

	return FHash32(Extension);
}

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
// FWriter
//

// ----------------------------------------------------------------
// Function:	Write
// Description: N/A
// ----------------------------------------------------------------
fint FWriter::Write(FReader& rInputStream, fint nBytes)
{
	if (!IsReady() || !rInputStream.IsReady())
		return 0;

	uint8 Buffer[4096];
	fint nBytesLeft = nBytes;
	fint nBytesWritten = 0;

	while (nBytesLeft > 0)
	{
		const fint ReadBlockSize = FMin(nBytesLeft, fint(sizeof(Buffer)));
		const fint nBytesRead = rInputStream.Read(Buffer, ReadBlockSize);

		if (nBytesRead == 0)
			break;

		nBytesWritten += Write(Buffer, nBytesRead);
		nBytesLeft -= nBytesRead;
	}

	return nBytesWritten;
}

// ----------------------------------------------------------------
// Function:	operator <<
// Description: N/A
// ----------------------------------------------------------------
FWriter& operator << (FWriter& s, const char* v)
{
	const uint32 Length = FStringTools::Length(v);

	s << Length;
	s.Write(v, Length);

	return s;
}

// ----------------------------------------------------------------
// Function:	operator <<
// Description: N/A
// ----------------------------------------------------------------
FWriter& operator << (FWriter& rOut, FReader& rIn)
{
	rOut.Write(rIn, rIn.GetSize() - rIn.GetPosition());
	return rOut;
}

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
// FBlockReader
//

// ----------------------------------------------------------------
// Function:	FBlockReader
// Description: N/A
// ----------------------------------------------------------------
FBlockReader::FBlockReader(FReader& rStream) : FChainReader(rStream), m_BufferLeft(0)
{
	m_pBuffer = new int8 [STREAM_BUFFER_SIZE_READ];
	m_pBufferEnd = nullptr;
}

// ----------------------------------------------------------------
// Function:	~FBlockReader
// Description: N/A
// ----------------------------------------------------------------
FBlockReader::~FBlockReader()
{
	delete [] m_pBuffer;
}

// ----------------------------------------------------------------
// Function:	Read
// Description: N/A
// ----------------------------------------------------------------
fint FBlockReader::Read(void* pDest, fint nBytesToRead)
{
	if (m_BufferLeft >= nBytesToRead)
	{
		// Read is completely buffered
		FMemory::Copy(pDest, m_pBufferEnd - m_BufferLeft, (int)nBytesToRead);
		m_BufferLeft -= (int)nBytesToRead;
		return nBytesToRead;
	}

	fint nBytesRead = m_BufferLeft;

	if (m_BufferLeft > 0)
	{
		// Read is partly buffered
		FMemory::Copy(pDest, m_pBufferEnd - m_BufferLeft, m_BufferLeft);
		nBytesToRead -= m_BufferLeft;
		m_BufferLeft = 0;
	}

	if (nBytesToRead > 0)
	{
		// Read remaining data from source stream
		if (nBytesToRead < STREAM_BUFFER_SIZE_READ)
		{
			// Fill buffer and read from it
			m_BufferLeft = (int)FChainReader::Read(m_pBuffer, STREAM_BUFFER_SIZE_READ);
			m_pBufferEnd = m_pBuffer + m_BufferLeft;

			const int nBytesToCopy = FMin(m_BufferLeft, (int)nBytesToRead);
			FMemory::Copy((int8*)pDest + nBytesRead, m_pBuffer, nBytesToCopy);

			nBytesRead += nBytesToCopy;
			m_BufferLeft -= nBytesToCopy;
		}
		else
		{
			// Bypass buffering if requested read is larger than the buffer size
			nBytesRead += FChainReader::Read((int8*)pDest + nBytesRead, nBytesToRead);
		}
	}

	return nBytesRead;
}

// ----------------------------------------------------------------
// Function:	Seek
// Description: N/A
// ----------------------------------------------------------------
bool FBlockReader::Seek(FSeekOrigin Origin, fint Offset)
{
	bool bSuccess;

	if (Origin == F_SEEK_BEGIN)
		bSuccess = FChainReader::Seek(F_SEEK_BEGIN, Offset);
	else if (Origin == F_SEEK_END)
		bSuccess = FChainReader::Seek(F_SEEK_END, Offset);
	else /*if (Origin == F_SEEK_CURRENT)*/
		bSuccess = FChainReader::Seek(F_SEEK_BEGIN, GetPosition() + Offset);

	// Flush
	m_BufferLeft = 0;

	return bSuccess;
}

// ----------------------------------------------------------------
// Function:	IsEOF
// Description: N/A
// ----------------------------------------------------------------
bool FBlockReader::IsEOF() const
{
	return m_BufferLeft == 0 && FChainReader::IsEOF();
}

// ----------------------------------------------------------------
// Function:	GetPosition
// Description: N/A
// ----------------------------------------------------------------
fint FBlockReader::GetPosition() const
{
	return FChainReader::GetPosition() - m_BufferLeft;
}

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
// FBlockWriter
//

// ----------------------------------------------------------------
// Function:	FBlockWriter
// Description: N/A
// ----------------------------------------------------------------
FBlockWriter::FBlockWriter(FWriter& rStream) : FChainWriter(rStream), m_BufferPos(0)
{
	m_pBuffer = new int8 [STREAM_BUFFER_SIZE_WRITE];
}

// ----------------------------------------------------------------
// Function:	~FBlockWriter
// Description: N/A
// ----------------------------------------------------------------
FBlockWriter::~FBlockWriter()
{
	InternalFlush();

	delete [] m_pBuffer;
}

// ----------------------------------------------------------------
// Function:	Write
// Description: N/A
// ----------------------------------------------------------------
fint FBlockWriter::Write(const void* pSrc, fint nBytes)
{
	if (nBytes > STREAM_BUFFER_SIZE_WRITE)
	{
		InternalFlush();
		return FChainWriter::Write(pSrc, nBytes);
	}
	else
	{
		if (m_BufferPos + nBytes > STREAM_BUFFER_SIZE_WRITE)
			InternalFlush();

		FMemory::Copy(m_pBuffer + m_BufferPos, pSrc, (int)nBytes);
		m_BufferPos += (int)nBytes;
	}

	return nBytes;
}

// ----------------------------------------------------------------
// Function:	Seek
// Description: N/A
// ----------------------------------------------------------------
void FBlockWriter::Seek(FSeekOrigin Origin, fint Offset)
{
	InternalFlush();

	FChainWriter::Seek(Origin, Offset);
}

// ----------------------------------------------------------------
// Function:	InternalFlush
// Description: N/A
// ----------------------------------------------------------------
void FBlockWriter::InternalFlush()
{
	if (m_BufferPos > 0)
	{
		FChainWriter::Write(m_pBuffer, m_BufferPos);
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
	FChainWriter::Flush();
}

// ----------------------------------------------------------------
// Function:	GetPosition
// Description: N/A
// ----------------------------------------------------------------
fint FBlockWriter::GetPosition() const
{
	return FChainWriter::GetPosition() + m_BufferPos;
}

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
// FBitReader
//

// ----------------------------------------------------------------
// Function:	FBitReader
// Description: N/A
// ----------------------------------------------------------------
FBitReader::FBitReader(FReader& rStream, uint8 nTrailBits) : FChainReader(rStream), m_Byte(0), m_iBit(255), m_nTrailBits(nTrailBits)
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
		FChainReader::Read(&m_Byte, 1);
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
	return FChainReader::IsEOF() && m_iBit >= 8-m_nTrailBits;
}

// ----------------------------------------------------------------
// Function:	GetPosition
// Description: N/A
// ----------------------------------------------------------------
fint FBitReader::GetPosition() const
{
	return m_iBit >> 3;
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
void FBitWriter::Flush(FWriter& rStream, bool bWriteTrailBits)
{
	if (bWriteTrailBits)
		rStream.Write(uint8(8 - m_iBit));

	rStream.Write(m_Bytes.GetPtr(), m_Bytes.GetNum());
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
	m_FormatHash = GetFormatFromFilename(pFilename);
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
	m_FormatHash = GetFormatFromFilename(pFilename);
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
	const fint nBytesLeft = m_Size - m_Position;
	if (nBytes > nBytesLeft)
		nBytes = nBytesLeft;

	FMemory::Copy(pDest, m_pData + m_Position, (int)nBytes);
	m_Position += nBytes;

	return nBytes;
}

// ----------------------------------------------------------------
// Function:	Seek
// Description: N/A
// ----------------------------------------------------------------
bool FMemoryReader::Seek(FSeekOrigin Origin, fint Offset)
{
	switch (Origin)
	{
		case F_SEEK_BEGIN:
			m_Position = Offset;
			break;
		case F_SEEK_END:
			m_Position = m_Size + Offset;
			break;
		case F_SEEK_CURRENT:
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
// Description: N/A
// ----------------------------------------------------------------
void FMemoryWriter::Clear()
{
	m_Position = 0;
	m_Bytes.Clear();
}

// ----------------------------------------------------------------
// Function:	Reserve
// Description: N/A
// ----------------------------------------------------------------
void FMemoryWriter::Reserve(int Size)
{
	m_Bytes.Reserve(Size);
}

// ----------------------------------------------------------------
// Function:	Seek
// Description: N/A
// ----------------------------------------------------------------
void FMemoryWriter::Seek(FSeekOrigin Origin, fint Offset)
{
	switch (Origin)
	{
	case F_SEEK_BEGIN:
		m_Position = (int)Offset;
		break;
	case F_SEEK_END:
		m_Position = m_Bytes.GetNum() + (int)Offset;
		break;
	case F_SEEK_CURRENT:
		m_Position += (int)Offset;
		break;
	}

	F_ASSERT(m_Position >= 0 && m_Position <= m_Bytes.GetNum());
}

// ----------------------------------------------------------------
// Function:	Write
// Description: N/A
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
