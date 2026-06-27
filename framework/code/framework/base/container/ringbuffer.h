// ----------------------------------------------------------------
// File: ringbuffer.h
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#pragma once

#include <framework/base/base.h>

// ----------------------------------------------------------------
// Class:		FRingBuffer
// Description:	TCapacity must be a power-of-two
// ----------------------------------------------------------------
template <typename TValue>
class FRingBuffer
{
public:
	FRingBuffer() { }
	FRingBuffer(const FRingBuffer&) = delete;
	~FRingBuffer() = default;

	// Init buffer
	void SetMemory(TValue* pBuffer, uint nCapacity);
	// Destroy buffer
	void ReleaseMemory();

	// Remove all elements
	void Clear();
	// Push a new element at the end, returns false if buffer is full
	bool Push(const TValue& Value);
	// Push a new element at the end (move), returns false if buffer is full
	bool Push(TValue&& Value);
	// Pop the first element and returns true or returns false if the buffer was empty
	bool Pop(TValue& rValue);
	// Discard the first element and returns true if successful
	bool Discard();
	// Peek the first element without removing it, returns nullptr if empty
	TValue* Peek();
	// Peek the first element without removing it (const), returns nullptr if empty
	const TValue* Peek() const;

	// Returns true if empty
	bool IsEmpty() const { return m_iReadHead == m_iWriteHead; }
	// Returns true if full
	bool IsFull() const { return GetNumFree() == 0; }
	// Returns the buffer capacity
	uint GetCapacity() const { return m_nCapacity; }
	// Returns number of free slots
	uint GetNumFree() const { return m_nCapacity - (m_iWriteHead - m_iReadHead); }
	// Returns number of stored values
	uint GetNumStored() const { return m_iWriteHead - m_iReadHead; }

private:
	uint m_nCapacity = 0;
	uint m_iReadHead = 0;
	uint m_iWriteHead = 0;
	TValue* m_pBuffer = nullptr;
};

// ----------------------------------------------------------------
// Function:	SetMemory
// Description:	N/A
// ----------------------------------------------------------------
template <typename TValue>
void FRingBuffer<TValue>::SetMemory(TValue* pBuffer, uint nCapacity)
{
	F_ASSERT_MSG(nCapacity > 1 && !(nCapacity & (nCapacity - 1)), "TCapacity must be a power-of-two");

	m_pBuffer = pBuffer;
	m_nCapacity = nCapacity;
}

// ----------------------------------------------------------------
// Function:	ReleaseMemory
// Description:	N/A
// ----------------------------------------------------------------
template <typename TValue>
void FRingBuffer<TValue>::ReleaseMemory()
{
	m_pBuffer = nullptr;
	m_nCapacity = 0;
	m_iReadHead = 0;
	m_iWriteHead = 0;
}

// ----------------------------------------------------------------
// Function:	Clear
// Description:	N/A
// ----------------------------------------------------------------
template <typename TValue>
void FRingBuffer<TValue>::Clear()
{
	m_iReadHead = 0;
	m_iWriteHead = 0;
}

// ----------------------------------------------------------------
// Function:	Push
// Description:	N/A
// ----------------------------------------------------------------
template <typename TValue>
bool FRingBuffer<TValue>::Push(const TValue& Value)
{
	if (m_iWriteHead - m_iReadHead >= m_nCapacity)
		return false;

	m_pBuffer[m_iWriteHead++ & (m_nCapacity - 1)] = Value;
	return true;
}

// ----------------------------------------------------------------
// Function:	Push
// Description:	N/A
// ----------------------------------------------------------------
template <typename TValue>
bool FRingBuffer<TValue>::Push(TValue&& Value)
{
	if (m_iWriteHead - m_iReadHead >= m_nCapacity)
		return false;

	m_pBuffer[m_iWriteHead++ & (m_nCapacity - 1)] = FMove(Value);
	return true;
}

// ----------------------------------------------------------------
// Function:	Pop
// Description:	N/A
// ----------------------------------------------------------------
template <typename TValue>
bool FRingBuffer<TValue>::Pop(TValue& rValue)
{
	if (m_iWriteHead > m_iReadHead)
	{
		rValue = m_pBuffer[m_iReadHead++ & (m_nCapacity - 1)];
		return true;
	}

	return false;
}

// ----------------------------------------------------------------
// Function:	Discard
// Description:	N/A
// ----------------------------------------------------------------
template <typename TValue>
bool FRingBuffer<TValue>::Discard()
{
	if (m_iWriteHead > m_iReadHead)
	{
		m_iReadHead++;
		return true;
	}

	return false;
}

// ----------------------------------------------------------------
// Function:	Peek
// Description:	N/A
// ----------------------------------------------------------------
template <typename TValue>
TValue* FRingBuffer<TValue>::Peek()
{
	if (m_iWriteHead > m_iReadHead)
		return &m_pBuffer[m_iReadHead & (m_nCapacity - 1)];

	return nullptr;
}

// ----------------------------------------------------------------
// Function:	Peek
// Description:	N/A
// ----------------------------------------------------------------
template <typename TValue>
const TValue* FRingBuffer<TValue>::Peek() const
{
	if (m_iWriteHead > m_iReadHead)
		return &m_pBuffer[m_iReadHead & (m_nCapacity - 1)];

	return nullptr;
}

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

// ----------------------------------------------------------------
// Class:		FRingBufferInplace
// Description:	N/A
// ----------------------------------------------------------------
template <typename TValue, int TCapacity>
class FRingBufferInplace : public FRingBuffer<TValue>
{
	static_assert(TCapacity > 1 && !(TCapacity & (TCapacity - 1)), "TCapacity must be a power-of-two");

public:
	FRingBufferInplace() { FRingBuffer<TValue>::SetMemory(m_aBuffer, TCapacity); }

private:
	TValue m_aBuffer[TCapacity];
};

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

// ----------------------------------------------------------------
// Class:		FRingBufferHeap
// Description:	N/A
// ----------------------------------------------------------------
template <typename TValue>
class FRingBufferHeap : public FRingBuffer<TValue>
{
public:
	~FRingBufferHeap() { Free(); }

	void Alloc(int nCapacity);
	void Free();

private:
	TValue* m_pHeapBuffer = nullptr;
};

// ----------------------------------------------------------------
// Function:	Alloc
// Description:	N/A
// ----------------------------------------------------------------
template <typename TValue>
void FRingBufferHeap<TValue>::Alloc(int nCapacity)
{
	F_ASSERT(m_pHeapBuffer == nullptr);

	m_pHeapBuffer = new TValue [nCapacity];

	FRingBuffer<TValue>::SetMemory(m_pHeapBuffer, nCapacity);
}

// ----------------------------------------------------------------
// Function:	Free
// Description:	N/A
// ----------------------------------------------------------------
template <typename TValue>
void FRingBufferHeap<TValue>::Free()
{
	FRingBuffer<TValue>::ReleaseMemory();

	delete [] m_pHeapBuffer;
	m_pHeapBuffer = nullptr;
}
