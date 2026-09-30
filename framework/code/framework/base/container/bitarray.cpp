// ----------------------------------------------------------------
// File: bitarray.cpp
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#include <framework/base/memory/memory.h>
#include "bitarray.h"

// ----------------------------------------------------------------
// Function:	FBitArray
// Description:	N/A
// ----------------------------------------------------------------
FBitArray::FBitArray()
{
	m_pBuffer = nullptr;
	m_nBits = 0;
}

// ----------------------------------------------------------------
// Function:	FBitArray
// Description:	N/A
// ----------------------------------------------------------------
FBitArray::FBitArray(uint nBits) : FBitArray()
{
	SetNum(nBits);
}

// ----------------------------------------------------------------
// Function:	FBitArray
// Description:	N/A
// ----------------------------------------------------------------
FBitArray::FBitArray(FBitArray&& rOther) noexcept
{
	m_pBuffer = FExchange(rOther.m_pBuffer, nullptr);
	m_nBits = FExchange(rOther.m_nBits, 0);
}

// ----------------------------------------------------------------
// Function:	FBitArray
// Description:	N/A
// ----------------------------------------------------------------
FBitArray::FBitArray(const FBitArray& Other) : FBitArray()
{
	*this = Other;
}

// ----------------------------------------------------------------
// Function:	~FBitArray
// Description:	N/A
// ----------------------------------------------------------------
FBitArray::~FBitArray()
{
	delete [] m_pBuffer;
}

// ----------------------------------------------------------------
// Function:	SetNum
// Description:	N/A
// ----------------------------------------------------------------
void FBitArray::SetNum(uint nBits)
{
	delete [] m_pBuffer;

	m_pBuffer = nBits > 0 ? new uint64[GetNumInt64FromBits(nBits)] : nullptr;
	m_nBits = nBits;

	ClearBits();
}

// ----------------------------------------------------------------
// Function:	ClearBits
// Description:	N/A
// ----------------------------------------------------------------
void FBitArray::ClearBits()
{
	if (m_nBits > 0)
	{
		const int nBytes = GetNumBytesFromBits(m_nBits);
		FMemory::Zero(m_pBuffer, nBytes);
	}
}

// ----------------------------------------------------------------
// Function:	SetBit
// Description:	N/A
// ----------------------------------------------------------------
void FBitArray::SetBit(uint iBit, bool bValue)
{
	F_ASSERT(iBit < m_nBits);
	if (bValue)
		m_pBuffer[iBit >> 6] |= 1ULL << (iBit & 63);
	else
		m_pBuffer[iBit >> 6] &= ~(1ULL << (iBit & 63));
}

// ----------------------------------------------------------------
// Function:	GetBit
// Description:	N/A
// ----------------------------------------------------------------
bool FBitArray::GetBit(uint iBit) const
{
	F_ASSERT(iBit < m_nBits);
	return (m_pBuffer[iBit >> 6] & (1ULL << (iBit & 63))) != 0;
}

// ----------------------------------------------------------------
// Function:	operator =
// Description:	N/A
// ----------------------------------------------------------------
void FBitArray::operator = (const FBitArray& Other)
{
	if (this != &Other)
	{
		SetNum(Other.GetNum());
		if (m_nBits > 0)
			FMemory::Copy(m_pBuffer, Other.m_pBuffer, GetNumBytesFromBits(m_nBits));
	}
}

// ----------------------------------------------------------------
// Function:	operator =
// Description:	N/A
// ----------------------------------------------------------------
void FBitArray::operator = (FBitArray&& rOther) noexcept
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
// Description:	N/A
// ----------------------------------------------------------------
bool FBitArray::operator == (const FBitArray& Other) const
{
	// Lengths must be equal
	if (GetNum() != Other.GetNum())
		return false;
	if (m_nBits == 0)
		return true;

	return FMemory::IsEqual(m_pBuffer, Other.m_pBuffer, GetNumBytesFromBits(m_nBits));
}
