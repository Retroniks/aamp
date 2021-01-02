// ----------------------------------------------------------------
// File: ringbuffer.h
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#pragma once

#include <framework/base/base.h>

// ----------------------------------------------------------------
// Class:		FRingBuffer
// Description: TCapacity must be a power-of-two
// ----------------------------------------------------------------
template <typename TIndex, typename TValue, int TCapacity>
class FRingBuffer
{
public:
	FRingBuffer();
	~FRingBuffer() { }

	// Load the first value and returns true or returns false if the buffer was empty
	bool Load(TValue&);
	// Store a new value at the end
	void Store(const TValue&);

	// Returns true if empty
	bool IsEmpty() const { return m_iReadHead == m_iWriteHead; }
	// Returns number of stored values
	int GetNumStored() const { return m_iWriteHead - m_iReadHead; }
	// Returns number of free slots
	int GetNumFree() const { return TCapacity - (m_iWriteHead - m_iReadHead); }

private:
	TIndex m_iReadHead;
	TIndex m_iWriteHead;
	TValue m_aBuffer[TCapacity];
};

// ----------------------------------------------------------------
// Function:	FRingBuffer
// Description: N/A
// ----------------------------------------------------------------
template <typename TIndex, typename TValue, int TCapacity>
FRingBuffer<TIndex, TValue, TCapacity>::FRingBuffer()
	: m_iReadHead(0)
	, m_iWriteHead(0)
{
	F_ASSERT_STATIC(TCapacity > 1 && !(TCapacity & (TCapacity - 1))); // TCapacity must be a power-of-two
}

// ----------------------------------------------------------------
// Function:	Load
// Description: N/A
// ----------------------------------------------------------------
template <typename TIndex, typename TValue, int TCapacity>
bool FRingBuffer<TIndex, TValue, TCapacity>::Load(TValue& rValue)
{
	if (m_iWriteHead > m_iReadHead)
	{
		rValue = m_aBuffer[m_iReadHead++ & (TCapacity - 1)];
		return true;
	}

	return false;
}

// ----------------------------------------------------------------
// Function:	Store
// Description: N/A
// ----------------------------------------------------------------
template <typename TIndex, typename TValue, int TCapacity>
void FRingBuffer<TIndex, TValue, TCapacity>::Store(const TValue& Value)
{
	F_ASSERT(m_iWriteHead - m_iReadHead < TCapacity);
	m_aBuffer[m_iWriteHead++ & (TCapacity - 1)] = Value;
}
