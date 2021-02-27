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

	// Remove all elements
	void Clear();
	// Push a new value at the end
	void Push(const TValue&);
	// Pop the first value and returns true or returns false if the buffer was empty
	bool Pop(TValue&);
	// Peek the first value without removing it, returns nullptr if empty
	TValue* Peek();
	// Discard the first value
	bool Discard();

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
// Function:	Clear
// Description: N/A
// ----------------------------------------------------------------
template <typename TIndex, typename TValue, int TCapacity>
void FRingBuffer<TIndex, TValue, TCapacity>::Clear()
{
	m_iReadHead = m_iWriteHead = 0;
}

// ----------------------------------------------------------------
// Function:	Push
// Description: N/A
// ----------------------------------------------------------------
template <typename TIndex, typename TValue, int TCapacity>
void FRingBuffer<TIndex, TValue, TCapacity>::Push(const TValue& Value)
{
	F_ASSERT(m_iWriteHead - m_iReadHead < TCapacity);
	m_aBuffer[m_iWriteHead++ & (TCapacity - 1)] = Value;
}

// ----------------------------------------------------------------
// Function:	Pop
// Description: N/A
// ----------------------------------------------------------------
template <typename TIndex, typename TValue, int TCapacity>
bool FRingBuffer<TIndex, TValue, TCapacity>::Pop(TValue& rValue)
{
	if (m_iWriteHead > m_iReadHead)
	{
		rValue = m_aBuffer[m_iReadHead++ & (TCapacity - 1)];
		return true;
	}

	return false;
}

// ----------------------------------------------------------------
// Function:	Peek
// Description: N/A
// ----------------------------------------------------------------
template <typename TIndex, typename TValue, int TCapacity>
TValue* FRingBuffer<TIndex, TValue, TCapacity>::Peek()
{
	if (m_iWriteHead > m_iReadHead)
		return &m_aBuffer[m_iReadHead & (TCapacity - 1)];

	return nullptr;
}

// ----------------------------------------------------------------
// Function:	Discard
// Description: N/A
// ----------------------------------------------------------------
template <typename TIndex, typename TValue, int TCapacity>
bool FRingBuffer<TIndex, TValue, TCapacity>::Discard()
{
	if (m_iWriteHead > m_iReadHead)
	{
		m_iReadHead++;
		return true;
	}

	return false;
}
