// ----------------------------------------------------------------
// File: bitarray.cpp
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#include <framework/base/memory/memory.h>
#include "bitarray.h"

// ----------------------------------------------------------------
// Function:	FBitArray
// Description: N/A
// ----------------------------------------------------------------
FBitArray::FBitArray()
{
	m_pBuffer = nullptr;
	m_nBits = 0;
}

// ----------------------------------------------------------------
// Function:	FBitArray
// Description: N/A
// ----------------------------------------------------------------
FBitArray::FBitArray(uint nBits)
{
	m_pBuffer = new uint8 [GetNumBytesFromBits(nBits)];
	m_nBits = nBits;
}

// ----------------------------------------------------------------
// Function:	FBitArray
// Description: N/A
// ----------------------------------------------------------------
FBitArray::FBitArray(FBitArray&& rOther)
{
	m_pBuffer = FExchange(rOther.m_pBuffer, nullptr);
	m_nBits = FExchange(rOther.m_nBits, 0);
}

// ----------------------------------------------------------------
// Function:	FBitArray
// Description: N/A
// ----------------------------------------------------------------
FBitArray::FBitArray(const FBitArray& Other)
{
	m_pBuffer = nullptr;
	*this = Other;
}

// ----------------------------------------------------------------
// Function:	~FBitArray
// Description: N/A
// ----------------------------------------------------------------
FBitArray::~FBitArray()
{
	delete [] m_pBuffer;
}

// ----------------------------------------------------------------
// Function:	Clear
// Description: N/A
// ----------------------------------------------------------------
void FBitArray::Clear()
{
	F_ASSERT(m_pBuffer != nullptr);

	const int nBytes = GetNumBytesFromBits(m_nBits);
	FMemory::Zero(m_pBuffer, nBytes);
}

// ----------------------------------------------------------------
// Function:	SetLength
// Description: N/A
// ----------------------------------------------------------------
void FBitArray::SetNum(uint nBits)
{
	delete [] m_pBuffer;

	const int nBytes = GetNumBytesFromBits(nBits);

	m_pBuffer = new uint8 [nBytes];
	m_nBits = nBits;

	FMemory::Zero(m_pBuffer, nBytes);
}

// ----------------------------------------------------------------
// Function:	SetBit
// Description: N/A
// ----------------------------------------------------------------
void FBitArray::SetBit(uint iBit, bool bValue)
{
	F_ASSERT(iBit < m_nBits);
	if (bValue)
		m_pBuffer[iBit >> 3] |= 1 << (iBit & 7);
	else
		m_pBuffer[iBit >> 3] &= ~(1 << (iBit & 7));
}

// ----------------------------------------------------------------
// Function:	GetBit
// Description: N/A
// ----------------------------------------------------------------
bool FBitArray::GetBit(uint iBit) const
{
	F_ASSERT(iBit < m_nBits);
	return (m_pBuffer[iBit >> 3] & (1 << (iBit & 7))) != 0;
}

// ----------------------------------------------------------------
// Function:	operator =
// Description: N/A
// ----------------------------------------------------------------
void FBitArray::operator = (const FBitArray& Other)
{
	if (this != &Other)
	{
		SetNum(Other.GetNum());
		FMemory::Copy(m_pBuffer, Other.m_pBuffer, GetNumBytesFromBits(m_nBits));
	}
}

// ----------------------------------------------------------------
// Function:	operator =
// Description: N/A
// ----------------------------------------------------------------
void FBitArray::operator = (FBitArray&& rOther)
{
	if (this != &rOther)
	{
		delete [] m_pBuffer;

		m_nBits = FExchange(rOther.m_nBits, 0);
		m_pBuffer = FExchange(rOther.m_pBuffer, nullptr);
	}
}

// ----------------------------------------------------------------
// Function:	operator ==
// Description: N/A
// ----------------------------------------------------------------
bool FBitArray::operator == (const FBitArray& Other) const
{
	// Lengths must be equal
	if (GetNum() != Other.GetNum())
		return false;

	// Compare whole bytes
	const uint nBytesToCompare = m_nBits >> 3;
	if (!FMemory::IsEqual(m_pBuffer, Other.m_pBuffer, nBytesToCompare))
		return false;

	// Compare any remainder bits
	const uint iFirstRemainderBit = nBytesToCompare * 8;
	for (uint i = m_nBits - 1; i >= iFirstRemainderBit; i--)
	{
		if (GetBit(i) != Other.GetBit(i))
			return false;
	}

	return true;
}
