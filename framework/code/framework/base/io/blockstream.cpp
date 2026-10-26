// ----------------------------------------------------------------
// File: blockstream.cpp
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#include <framework/base/memory/memory.h>
#include "blockstream.h"

static constexpr int STREAM_BUFFER_SIZE_READ	= F_KIBIBYTES(64);
static constexpr int STREAM_BUFFER_SIZE_WRITE	= F_KIBIBYTES(64);

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
// FBlockReader
//

// ----------------------------------------------------------------
// Function:	FBlockReader
// Description:	N/A
// ----------------------------------------------------------------
FBlockReader::FBlockReader(FReader& rStream) : FChainReader(rStream), m_BufferLeft(0)
{
	m_pBuffer = new int8 [STREAM_BUFFER_SIZE_READ];
	m_pBufferEnd = nullptr;
}

// ----------------------------------------------------------------
// Function:	~FBlockReader
// Description:	N/A
// ----------------------------------------------------------------
FBlockReader::~FBlockReader()
{
	delete [] m_pBuffer;
}

// ----------------------------------------------------------------
// Function:	Read
// Description:	N/A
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
// Description:	N/A
// ----------------------------------------------------------------
bool FBlockReader::Seek(FSeekOrigin Origin, fint Offset)
{
	bool bSuccess;

	if (Origin == FSeekOrigin::BEGIN)
		bSuccess = FChainReader::Seek(FSeekOrigin::BEGIN, Offset);
	else if (Origin == FSeekOrigin::END)
		bSuccess = FChainReader::Seek(FSeekOrigin::END, Offset);
	else /*if (Origin == FSeekOrigin::CURRENT)*/
		bSuccess = FChainReader::Seek(FSeekOrigin::BEGIN, GetPosition() + Offset);

	// Flush
	m_BufferLeft = 0;

	return bSuccess;
}

// ----------------------------------------------------------------
// Function:	IsEOF
// Description:	N/A
// ----------------------------------------------------------------
bool FBlockReader::IsEOF() const
{
	return m_BufferLeft == 0 && FChainReader::IsEOF();
}

// ----------------------------------------------------------------
// Function:	GetPosition
// Description:	N/A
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
// Description:	N/A
// ----------------------------------------------------------------
FBlockWriter::FBlockWriter(FWriter& rStream) : FChainWriter(rStream), m_BufferPos(0)
{
	m_pBuffer = new int8 [STREAM_BUFFER_SIZE_WRITE];
}

// ----------------------------------------------------------------
// Function:	~FBlockWriter
// Description:	N/A
// ----------------------------------------------------------------
FBlockWriter::~FBlockWriter()
{
	InternalFlush();

	delete [] m_pBuffer;
}

// ----------------------------------------------------------------
// Function:	Write
// Description:	N/A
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
// Description:	N/A
// ----------------------------------------------------------------
void FBlockWriter::Seek(FSeekOrigin Origin, fint Offset)
{
	InternalFlush();

	FChainWriter::Seek(Origin, Offset);
}

// ----------------------------------------------------------------
// Function:	InternalFlush
// Description:	N/A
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
// Description:	N/A
// ----------------------------------------------------------------
void FBlockWriter::Flush()
{
	InternalFlush();
	FChainWriter::Flush();
}

// ----------------------------------------------------------------
// Function:	GetPosition
// Description:	N/A
// ----------------------------------------------------------------
fint FBlockWriter::GetPosition() const
{
	return FChainWriter::GetPosition() + m_BufferPos;
}
