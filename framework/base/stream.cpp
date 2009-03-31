// ----------------------------------------------------------------
// File: stream.cpp
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#include <cstring>
#include "stream.h"

// ----------------------------------------------------------------
// Function:	CBufferedInputStream
// Description: None
// ----------------------------------------------------------------
NFramework::CBufferedInputStream::CBufferedInputStream(CInputStream &rStream, int BufferSize /*= 1024*/) :
	m_rStream(rStream),	m_BufferSize(BufferSize), m_BufferLeft(0)
{
	m_pBuffer = new int8 [m_BufferSize];
	m_pBufferEnd = 0x0;
}

// ----------------------------------------------------------------
// Function:	~CBufferedInputStream
// Description: None
// ----------------------------------------------------------------
NFramework::CBufferedInputStream::~CBufferedInputStream()
{
	FW_SAFEARRAYDELETE(m_pBuffer);
}

// ----------------------------------------------------------------
// Function:	Read
// Description: None
// ----------------------------------------------------------------
int NFramework::CBufferedInputStream::Read(void *pDest, int NumBytes)
{
	if (m_BufferLeft >= NumBytes)
	{
		memcpy(pDest, m_pBufferEnd - m_BufferLeft, NumBytes);
		m_BufferLeft -= NumBytes;
		return NumBytes;
	}

	if (m_BufferLeft > 0)
	{
		// Copy remaining bytes
		memcpy(pDest, m_pBufferEnd - m_BufferLeft, m_BufferLeft);
		NumBytes -= m_BufferLeft;
	}

	int NumBytesRead = m_BufferLeft;

	while (NumBytes > 0 && !m_rStream.IsEOF())
	{
		// Fill buffer
		m_BufferLeft = m_rStream.Read(m_pBuffer, m_BufferSize);
		m_pBufferEnd = m_pBuffer + m_BufferLeft;

		// Copy
		int NumBytesToCopy = Min(NumBytes, m_BufferLeft);
		memcpy((int8*)pDest + NumBytesRead, m_pBuffer, NumBytesToCopy);

		NumBytes -= NumBytesToCopy;
		NumBytesRead += NumBytesToCopy;
		m_BufferLeft -= NumBytesToCopy;
	}

	return NumBytesRead;
}

// ----------------------------------------------------------------
// Function:	Seek
// Description: None
// ----------------------------------------------------------------
void NFramework::CBufferedInputStream::Seek(ESeekOrigin Origin, int Offset)
{
	if (Origin == S_SET)
		m_rStream.Seek(S_SET, Offset);
	else /*if (Origin == S_CURRENT)*/
		m_rStream.Seek(S_SET, GetPosition() + Offset);

	// Flush
	m_BufferLeft = 0;
}

// ----------------------------------------------------------------
// Function:	IsReady
// Description: None
// ----------------------------------------------------------------
bool NFramework::CBufferedInputStream::IsReady() const
{
	return m_rStream.IsReady();
}

// ----------------------------------------------------------------
// Function:	IsEOF
// Description: None
// ----------------------------------------------------------------
bool NFramework::CBufferedInputStream::IsEOF() const
{
	return m_BufferLeft == 0 && m_rStream.IsEOF();
}

// ----------------------------------------------------------------
// Function:	GetHash
// Description: None
// ----------------------------------------------------------------
int NFramework::CBufferedInputStream::GetHash() const
{
	return m_rStream.GetHash();
}

// ----------------------------------------------------------------
// Function:	GetSize
// Description: None
// ----------------------------------------------------------------
int NFramework::CBufferedInputStream::GetSize() const
{
	return m_rStream.GetSize();
}

// ----------------------------------------------------------------
// Function:	GetPosition
// Description: None
// ----------------------------------------------------------------
int NFramework::CBufferedInputStream::GetPosition() const
{
	return m_rStream.GetPosition() - m_BufferLeft;
}

// ----------------------------------------------------------------
// Function:	GetFormat
// Description: None
// ----------------------------------------------------------------
NFramework::CStaticString NFramework::CBufferedInputStream::GetFormat() const
{
	return m_rStream.GetFormat();
}

// ----------------------------------------------------------------
// Function:	GetDebugName
// Description: None
// ----------------------------------------------------------------
NFramework::CStaticString NFramework::CBufferedInputStream::GetDebugName() const
{
	return m_rStream.GetDebugName();
}
