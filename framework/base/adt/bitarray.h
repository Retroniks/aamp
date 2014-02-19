// ----------------------------------------------------------------
// File: bitarray.h
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#pragma once

#include <framework/base/base.h>

// ----------------------------------------------------------------
// Class:		FBitArray
// Description: Generic array class
// ----------------------------------------------------------------
class FBitArray
{
public:
	// Construct a empty bit array
	FBitArray();
	// Construct a bit array with the specified length
	FBitArray(uint nBits);
	// Construct from another bit array
	FBitArray(const FBitArray&);
	//  Deconstruct
	~FBitArray();

	// Clear all bits to 0
	void Clear();
	// Set array length in bits
	void SetLength(uint nBits);
	// Set the value of the specified bit
	void SetBit(uint iBit, bool bValue);
	// Returns the value of the specified bit
	bool GetBit(uint iBit) const;
	// Returns the number of bits
	uint GetLength() const { return m_nBits; }

	// Copies the content of another array structure
	void operator = (const FBitArray&);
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
