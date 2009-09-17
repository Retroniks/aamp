// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// File: stream.cpp
//
// Copyright (C) Markus Buretorp
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

#include <cstring>
#include "stream.h"

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	IsEOF
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
bool NFramework::CInputStream::IsEOF() const
{
	return GetPosition() >= GetSize();
}

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	CBufferedInputStream
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
NFramework::CBufferedInputStream::CBufferedInputStream(CInputStream &rStream, int BufferSize /*= 1024*/) :
	m_rStream(rStream),	m_BufferSize(BufferSize), m_BufferLeft(0)
{
	m_pBuffer = new int8 [m_BufferSize];
	m_pBufferEnd = 0x0;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	~CBufferedInputStream
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
NFramework::CBufferedInputStream::~CBufferedInputStream()
{
	F_SAFEARRAYDELETE(m_pBuffer);
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	Read
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
int NFramework::CBufferedInputStream::Read(void *pDest, int nBytes)
{
	if (m_BufferLeft >= nBytes)
	{
		memcpy(pDest, m_pBufferEnd - m_BufferLeft, nBytes);
		m_BufferLeft -= nBytes;
		return nBytes;
	}

	if (m_BufferLeft > 0)
	{
		// Copy remaining bytes
		memcpy(pDest, m_pBufferEnd - m_BufferLeft, m_BufferLeft);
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
		memcpy((int8*)pDest + nBytesRead, m_pBuffer, nBytesToCopy);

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
void NFramework::CBufferedInputStream::Seek(ESeekOrigin Origin, int Offset)
{
	if (Origin == S_SET)
		m_rStream.Seek(S_SET, Offset);
	else /*if (Origin == S_CURRENT)*/
		m_rStream.Seek(S_SET, GetPosition() + Offset);

	// Flush
	m_BufferLeft = 0;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	IsReady
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
bool NFramework::CBufferedInputStream::IsReady() const
{
	return m_rStream.IsReady();
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	IsEOF
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
bool NFramework::CBufferedInputStream::IsEOF() const
{
	return m_BufferLeft == 0 && m_rStream.IsEOF();
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	GetSize
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
int NFramework::CBufferedInputStream::GetSize() const
{
	return m_rStream.GetSize();
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	GetPosition
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
int NFramework::CBufferedInputStream::GetPosition() const
{
	return m_rStream.GetPosition() - m_BufferLeft;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	GetSourceHash
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
int32 NFramework::CBufferedInputStream::GetSourceHash() const
{
	return m_rStream.GetSourceHash();
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	GetFormatHash
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
int32 NFramework::CBufferedInputStream::GetFormatHash() const
{
	return m_rStream.GetFormatHash();
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	GetDebugName
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
NFramework::CStaticString NFramework::CBufferedInputStream::GetDebugName() const
{
	return m_rStream.GetDebugName();
}
