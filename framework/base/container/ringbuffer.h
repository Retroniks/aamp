// ----------------------------------------------------------------
// File: ringbuffer.h
//
// Copyright (C) Markus Buretorp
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
	FRingBuffer() : m_iHead(0), m_iTail(0) { F_ASSERT_MSG(TCapacity && !(TCapacity & (TCapacity - 1)), "TCapacity must be a power-of-two"); }
	~FRingBuffer() { }

	// Gets the first value and returns true or returns false if the buffer was empty
	bool Get(TValue&);
	// Put a new value at the end of the ring buffer
	void Put(const TValue&);
	// Returns true if empty
	bool IsEmpty() const { return m_iHead == m_iTail; }

private:
	TIndex m_iHead;
	TIndex m_iTail;
	TValue m_aBuffer[TCapacity];
};

// ----------------------------------------------------------------
// Function:	Get
// Description: N/A
// ----------------------------------------------------------------
template <typename TIndex, typename TValue, int TCapacity>
bool FRingBuffer<TIndex, TValue, TCapacity>::Get(TValue& rValue)
{
	if (m_iTail > m_iHead)
	{
		rValue = m_aBuffer[m_iHead++ & (TCapacity - 1)];
		return true;
	}

	return false;
}

// ----------------------------------------------------------------
// Function:	Put
// Description: N/A
// ----------------------------------------------------------------
template <typename TIndex, typename TValue, int TCapacity>
void FRingBuffer<TIndex, TValue, TCapacity>::Put(const TValue& Value)
{
	F_ASSERT(m_iTail - m_iHead < TCapacity);
	m_aBuffer[m_iTail++ & (TCapacity - 1)] = Value;
}
