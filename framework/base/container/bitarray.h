// ----------------------------------------------------------------
// File: bitarray.h
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#pragma once

#include <framework/base/base.h>
#include <framework/base/memory/memory.h>

// ----------------------------------------------------------------
// Class:		FBitArray
// Description: N/A
// ----------------------------------------------------------------
class FBitArray
{
public:
	// Constructs an empty bit array
	FBitArray();
	// Constructs a bit array with the specified length
	FBitArray(uint nBits);
	// Constructs a copy of another array
	FBitArray(FBitArray&&);
	// Constructs from another bit array
	FBitArray(const FBitArray&);
	// Destruct
	~FBitArray();

	// Clear all bits to 0
	void Clear();
	// Set array length in bits
	void SetNum(uint nBits);
	// Set the value of the specified bit
	void SetBit(uint iBit, bool bValue);
	// Returns the value of the specified bit
	bool GetBit(uint iBit) const;
	// Returns the number of bits
	uint GetNum() const { return m_nBits; }

	// Copies the content of another instance
	void operator = (const FBitArray&);
	// Moves the content from another instance
	void operator = (FBitArray&&);
	// Compares this array with the other array
	bool operator == (const FBitArray&) const;
	// Compares this array with the other array
	bool operator != (const FBitArray& Other) const { return !(*this == Other); }

private:
	// Helper function to calculate the number of bytes required
	static int GetNumBytesFromBits(uint nBits) { return (nBits + 7) >> 3; }

	uint8* m_pBuffer;
	uint m_nBits;
};

// ----------------------------------------------------------------
// Class:		FBitArrayStatic
// Description: N/A
// ----------------------------------------------------------------
template <int TNumBytes>
class FBitArrayStatic
{
public:
	// Construct a empty bit array
	FBitArrayStatic();
	// Construct from another bit array
	FBitArrayStatic(const FBitArrayStatic<TNumBytes>&);

	// Clear all bits to 0
	void Clear();
	// Set the value of the specified bit
	void SetBit(uint iBit, bool bValue);
	// Returns the value of the specified bit
	bool GetBit(uint iBit) const;
	// Returns the number of bits
	uint GetNum() const { return TNumBytes * 8; }

	// Copies the content of another instance
	void operator = (const FBitArrayStatic<TNumBytes>&);
	// Compares this array with the other instance
	bool operator == (const FBitArrayStatic<TNumBytes>&) const;
	// Compares this array with the other instance
	bool operator != (const FBitArrayStatic<TNumBytes>& Other) const { return !(*this == Other); }

private:
	uint8 m_aBuffer[TNumBytes];
};

// ----------------------------------------------------------------
// Function:	FBitArrayStatic
// Description: N/A
// ----------------------------------------------------------------
template <int TNumBytes>
FBitArrayStatic<TNumBytes>::FBitArrayStatic()
{
	Clear();
}

// ----------------------------------------------------------------
// Function:	FBitArrayStatic
// Description: N/A
// ----------------------------------------------------------------
template <int TNumBytes>
FBitArrayStatic<TNumBytes>::FBitArrayStatic(const FBitArrayStatic<TNumBytes>& Other)
{
	*this = Other;
}

// ----------------------------------------------------------------
// Function:	Clear
// Description: N/A
// ----------------------------------------------------------------
template <int TNumBytes>
void FBitArrayStatic<TNumBytes>::Clear()
{
	FMemory::Zero(m_aBuffer);
}

// ----------------------------------------------------------------
// Function:	SetBit
// Description: N/A
// ----------------------------------------------------------------
template <int TNumBytes>
void FBitArrayStatic<TNumBytes>::SetBit(uint iBit, bool bValue)
{
	F_ASSERT(iBit < GetNum());
	if (bValue)
		m_aBuffer[iBit >> 3] |= 1 << (iBit & 7);
	else
		m_aBuffer[iBit >> 3] &= ~(1 << (iBit & 7));
}

// ----------------------------------------------------------------
// Function:	GetBit
// Description: N/A
// ----------------------------------------------------------------
template <int TNumBytes>
bool FBitArrayStatic<TNumBytes>::GetBit(uint iBit) const
{
	F_ASSERT(iBit < GetNum());
	return (m_aBuffer[iBit >> 3] & (1 << (iBit & 7))) != 0;
}

// ----------------------------------------------------------------
// Function:	operator =
// Description: N/A
// ----------------------------------------------------------------
template <int TNumBytes>
void FBitArrayStatic<TNumBytes>::operator = (const FBitArrayStatic<TNumBytes>& Other)
{
	if (this != &Other)
		FMemory::Copy(m_aBuffer, Other.m_aBuffer, TNumBytes);
}

// ----------------------------------------------------------------
// Function:	operator ==
// Description: N/A
// ----------------------------------------------------------------
template <int TNumBytes>
bool FBitArrayStatic<TNumBytes>::operator == (const FBitArrayStatic<TNumBytes>& Other) const
{
	return FMemory::Compare(m_aBuffer, Other.m_aBuffer, TNumBytes) == 0;
}
