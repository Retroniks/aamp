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
	FBitArray(FBitArray&&) noexcept;
	// Constructs from another bit array
	FBitArray(const FBitArray&);
	// Destruct
	~FBitArray();

	// Set array length in bits
	void SetNum(uint nBits);
	// Returns the number of bits
	uint GetNum() const { return m_nBits; }

	// Clear all bits to 0
	void ClearBits();
	// Set the value of the specified bit
	void SetBit(uint iBit, bool bValue);
	// Returns the value of the specified bit
	bool GetBit(uint iBit) const;

	// Copies the content of another instance
	void operator = (const FBitArray&);
	// Moves the content from another instance
	void operator = (FBitArray&&) noexcept;
	// Compares this array with the other array
	bool operator == (const FBitArray&) const;
	// Compares this array with the other array
	bool operator != (const FBitArray& Other) const { return !(*this == Other); }

private:
	// Helper function to calculate the number of uint64 required
	F_INLINE static int GetNumInt64FromBits(uint nBits) { return (nBits + 63) >> 6; }
	// Helper function to calculate the number of bytes required
	F_INLINE static int GetNumBytesFromBits(uint nBits) { return GetNumInt64FromBits(nBits) * sizeof(uint64); }

	uint64* m_pBuffer;
	uint m_nBits;
};

// ----------------------------------------------------------------
// Class:		FBitArrayStatic
// Description: N/A
// ----------------------------------------------------------------
template <int TNumBits>
class FBitArrayStatic
{
	static_assert(TNumBits > 0, "FBitArrayStatic must have a positive bit size");
	static constexpr int NumInt64 = (TNumBits + 63) / 64;
	static constexpr int NumBytes = NumInt64 * sizeof(uint64);

public:
	// Construct a empty bit array
	FBitArrayStatic();
	// Construct from another bit array
	FBitArrayStatic(const FBitArrayStatic<TNumBits>&);

	// Clear all bits to 0
	void ClearBits();
	// Set the value of the specified bit
	void SetBit(uint iBit, bool bValue);
	// Returns the value of the specified bit
	bool GetBit(uint iBit) const;
	// Returns the number of bits
	uint GetNum() const { return TNumBits; }

	// Copies the content of another instance
	void operator = (const FBitArrayStatic<TNumBits>&);
	// Compares this array with the other instance
	bool operator == (const FBitArrayStatic<TNumBits>&) const;
	// Compares this array with the other instance
	bool operator != (const FBitArrayStatic<TNumBits>& Other) const { return !(*this == Other); }

private:
	uint64 m_aBuffer[NumInt64];
};

// ----------------------------------------------------------------
// Function:	FBitArrayStatic
// Description: N/A
// ----------------------------------------------------------------
template <int TNumBits>
FBitArrayStatic<TNumBits>::FBitArrayStatic()
{
	ClearBits();
}

// ----------------------------------------------------------------
// Function:	FBitArrayStatic
// Description: N/A
// ----------------------------------------------------------------
template <int TNumBits>
FBitArrayStatic<TNumBits>::FBitArrayStatic(const FBitArrayStatic<TNumBits>& Other)
{
	*this = Other;
}

// ----------------------------------------------------------------
// Function:	ClearBits
// Description: N/A
// ----------------------------------------------------------------
template <int TNumBits>
void FBitArrayStatic<TNumBits>::ClearBits()
{
	FMemory::Zero(m_aBuffer, NumBytes);
}

// ----------------------------------------------------------------
// Function:	SetBit
// Description: N/A
// ----------------------------------------------------------------
template <int TNumBits>
void FBitArrayStatic<TNumBits>::SetBit(uint iBit, bool bValue)
{
	F_ASSERT(iBit < GetNum());
	if (bValue)
		m_aBuffer[iBit >> 6] |= 1ULL << (iBit & 63);
	else
		m_aBuffer[iBit >> 6] &= ~(1ULL << (iBit & 63));
}

// ----------------------------------------------------------------
// Function:	GetBit
// Description: N/A
// ----------------------------------------------------------------
template <int TNumBits>
bool FBitArrayStatic<TNumBits>::GetBit(uint iBit) const
{
	F_ASSERT(iBit < GetNum());
	return (m_aBuffer[iBit >> 6] & (1ULL << (iBit & 63))) != 0;
}

// ----------------------------------------------------------------
// Function:	operator =
// Description: N/A
// ----------------------------------------------------------------
template <int TNumBits>
void FBitArrayStatic<TNumBits>::operator = (const FBitArrayStatic<TNumBits>& Other)
{
	if (this != &Other)
		FMemory::Copy(m_aBuffer, Other.m_aBuffer, NumBytes);
}

// ----------------------------------------------------------------
// Function:	operator ==
// Description: N/A
// ----------------------------------------------------------------
template <int TNumBits>
bool FBitArrayStatic<TNumBits>::operator == (const FBitArrayStatic<TNumBits>& Other) const
{
	return FMemory::Compare(m_aBuffer, Other.m_aBuffer, NumBytes) == 0;
}
