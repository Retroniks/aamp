// ----------------------------------------------------------------
// File: circularbuffer.h
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#pragma once

#include <atomic>
#include <framework/base/base.h>

// ----------------------------------------------------------------
// Class:		FSPSCCircularBuffer
// Description:	Single-producer single-consumer streaming circular
//				buffer
// ----------------------------------------------------------------
template <typename TValue>
class FSPSCCircularBuffer
{
	// Elements are accessed atomically since the producer may overwrite elements while the consumer reads them
	F_ASSERT_STATIC(std::atomic<TValue>::is_always_lock_free);

public:
	FSPSCCircularBuffer() = default;
	FSPSCCircularBuffer(const FSPSCCircularBuffer&) = delete;
	~FSPSCCircularBuffer() = default;

	// Init buffer
	void SetMemory(std::atomic<TValue>* pBuffer, uint nCapacity);
	// Destroy buffer
	void ReleaseMemory();

	// Write nCount elements from the producer thread. Always succeeds and overwrites old data
	void Write(const TValue* pSrc, uint nCount);
	// Read the most recent elements, returns false if fewer than nCount elements have been written in total
	bool ReadLast(TValue* pDest, uint nCount) const;

	// Returns the total number of elements ever written (monotonically increasing)
	uint GetWriteCount() const { return m_iWriteHead.load(std::memory_order_relaxed); }
	// Returns the buffer capacity
	uint GetCapacity() const { return m_nCapacity; }

private:
	std::atomic<uint> m_iWriteHead = 0;
	uint m_nCapacity = 0;
	std::atomic<TValue>* m_pBuffer = nullptr;
};

// ----------------------------------------------------------------
// Function:	SetMemory
// Description:	N/A
// ----------------------------------------------------------------
template <typename TValue>
void FSPSCCircularBuffer<TValue>::SetMemory(std::atomic<TValue>* pBuffer, uint nCapacity)
{
	F_ASSERT_MSG(nCapacity > 1 && !(nCapacity & (nCapacity - 1)), "nCapacity must be a power-of-two");

	m_pBuffer = pBuffer;
	m_nCapacity = nCapacity;
	m_iWriteHead.store(0, std::memory_order_relaxed);
}

// ----------------------------------------------------------------
// Function:	ReleaseMemory
// Description:	N/A
// ----------------------------------------------------------------
template <typename TValue>
void FSPSCCircularBuffer<TValue>::ReleaseMemory()
{
	m_pBuffer = nullptr;
	m_nCapacity = 0;
	m_iWriteHead.store(0, std::memory_order_relaxed);
}

// ----------------------------------------------------------------
// Function:	Write
// Description:	Writes nCount elements into the circular buffer and
//				publishes them to the consumer with a release store
//				May overwrite elements not yet read by the consumer
// ----------------------------------------------------------------
template <typename TValue>
void FSPSCCircularBuffer<TValue>::Write(const TValue* pSrc, uint nCount)
{
	const uint Head = m_iWriteHead.load(std::memory_order_relaxed);

	for (uint i = 0; i < nCount; i++)
		m_pBuffer[(Head + i) & (m_nCapacity - 1)].store(pSrc[i], std::memory_order_relaxed);

	m_iWriteHead.store(Head + nCount, std::memory_order_release);
}

// ----------------------------------------------------------------
// Function:	ReadLast
// Description:	Acquires the current write position, then copies the
//				most recent nCount elements to pDest. Returns false if
//				the producer has not yet written nCount elements
//				Consumer stalled for more than nCapacity - nCount
//				writes may get a mix of old and new elements
// ----------------------------------------------------------------
template <typename TValue>
bool FSPSCCircularBuffer<TValue>::ReadLast(TValue* pDest, uint nCount) const
{
	const uint Head = m_iWriteHead.load(std::memory_order_acquire);

	if (Head < nCount)
		return false;

	const uint Start = Head - nCount;

	for (uint i = 0; i < nCount; i++)
		pDest[i] = m_pBuffer[(Start + i) & (m_nCapacity - 1)].load(std::memory_order_relaxed);

	return true;
}

// ----------------------------------------------------------------
// Class:		FSPSCCircularBufferHeap
// Description:	Heap-allocated variant of FSPSCCircularBuffer
// ----------------------------------------------------------------
template <typename TValue>
class FSPSCCircularBufferHeap : public FSPSCCircularBuffer<TValue>
{
public:
	~FSPSCCircularBufferHeap() { Free(); }

	void Alloc(int nCapacity);
	void Free();

private:
	std::atomic<TValue>* m_pHeapBuffer = nullptr;
};

// ----------------------------------------------------------------
// Function:	Alloc
// Description:	N/A
// ----------------------------------------------------------------
template <typename TValue>
void FSPSCCircularBufferHeap<TValue>::Alloc(int nCapacity)
{
	F_ASSERT(m_pHeapBuffer == nullptr);

	m_pHeapBuffer = new std::atomic<TValue> [nCapacity];

	FSPSCCircularBuffer<TValue>::SetMemory(m_pHeapBuffer, uint(nCapacity));
}

// ----------------------------------------------------------------
// Function:	Free
// Description:	N/A
// ----------------------------------------------------------------
template <typename TValue>
void FSPSCCircularBufferHeap<TValue>::Free()
{
	FSPSCCircularBuffer<TValue>::ReleaseMemory();

	delete [] m_pHeapBuffer;
	m_pHeapBuffer = nullptr;
}
