// ----------------------------------------------------------------
// File: bitstream.cpp
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#include "bitstream.h"

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
// FBitReader
//

// ----------------------------------------------------------------
// Function:	FBitReader
// Description: N/A
// ----------------------------------------------------------------
FBitReader::FBitReader(FReader& rStream, uint8 nTrailBits) : FChainReader(rStream), m_Byte(0), m_iBit(8), m_nTrailBits(nTrailBits)
{
	F_ASSERT(rStream.IsReady());
}

// ----------------------------------------------------------------
// Function:	ReadBit
// Description: N/A
// ----------------------------------------------------------------
int FBitReader::ReadBit()
{
	if (m_iBit == 8)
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
	if (m_iBit == 8)
	{
		uint8 Byte = 0;
		FChainReader::Read(&Byte, 1);
		return Byte;
	}

	uint8 Byte = 0;
	for (int i = 0; i < 8; i++)
		Byte |= ReadBit() << i;

	return Byte;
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
// Function:	IsEOF
// Description: N/A
// ----------------------------------------------------------------
bool FBitReader::IsEOF() const
{
	return FChainReader::IsEOF() && m_iBit >= 8 - m_nTrailBits;
}

// ----------------------------------------------------------------
// Function:	GetPosition
// Description: N/A
// ----------------------------------------------------------------
fint FBitReader::GetPosition() const
{
	return FChainReader::GetPosition() - (m_iBit < 8 ? 1 : 0);
}

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
// FBitWriter
//

// ----------------------------------------------------------------
// Function:	Write
// Description: N/A
// ----------------------------------------------------------------
fint FBitWriter::Write(const void* pSrc, fint nBytes)
{
	const uint8* pBytes = (const uint8*)pSrc;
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
	if (m_iBit == 8)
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
	if (m_iBit == 8)
	{
		m_Bytes.PushBack(Byte);
		return;
	}

	for (int i = 0; i < 8; i++)
		WriteBit(Byte & (1 << i));
}

// ----------------------------------------------------------------
// Function:	Flush
// Description: N/A
// ----------------------------------------------------------------
void FBitWriter::Flush(FWriter& rStream, bool bWriteTrailBits)
{
	const uint8 nTrailBits = (m_iBit < 8) ? uint8(8 - m_iBit) : 0;

	if (bWriteTrailBits)
		rStream.WriteNE(nTrailBits);

	rStream.Write(m_Bytes.GetPtr(), m_Bytes.GetNum());
}
