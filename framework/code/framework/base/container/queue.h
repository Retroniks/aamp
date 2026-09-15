// ----------------------------------------------------------------
// File: queue.h
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#pragma once

#include <framework/base/base.h>

// ----------------------------------------------------------------
// Class:		FQueue
// Description:	Dynamically growing segmented FIFO queue
// ----------------------------------------------------------------
template <typename T>
class FQueue
{
	static constexpr int BLOCK_TARGET_BYTES = 4096;
	static constexpr int BLOCK_CAPACITY = sizeof(T) >= BLOCK_TARGET_BYTES ? 1 : BLOCK_TARGET_BYTES / sizeof(T);

	// Fixed-capacity storage segment linked to the next queue block
	struct LBlock
	{
		LBlock() = default;
		~LBlock();

		T& Get(int iValue) { return *reinterpret_cast<T*>(m_aStorage + sizeof(T) * iValue); }
		const T& Get(int iValue) const { return *reinterpret_cast<const T*>(m_aStorage + sizeof(T) * iValue); }

		LBlock* m_pNext = nullptr;
		int m_iFirst = 0;
		int m_iEnd = 0;
		alignas(T) uint8 m_aStorage[sizeof(T) * BLOCK_CAPACITY];
	};

public:
	FQueue() = default;
	FQueue(const FQueue& Other);
	FQueue(FQueue&& rOther) noexcept;
	~FQueue();

	// Remove all values and release every block
	void Clear();
	// Append a value to the end of the queue
	void Push(const T& Value);
	// Append a value to the end of the queue using move semantics
	void Push(T&& Value);
	// Remove and return the first value
	T Pop();

	// Returns the first value
	T& GetFirst();
	// Returns the first value
	const T& GetFirst() const;
	// Returns the number of queued values
	int GetNum() const { return m_nValues; }
	// Returns true when the queue is empty
	bool IsEmpty() const { return m_nValues == 0; }
	// Returns true when the queue is not empty
	bool IsNonEmpty() const { return m_nValues > 0; }

	// Copy assignment operator
	FQueue& operator = (const FQueue& Other);
	// Move assignment operator
	FQueue& operator = (FQueue&& rOther) noexcept;

private:
	// Return a block with room for one more value
	LBlock* GetPushBlock();
	// Remove the empty first block
	void PopBlock();

private:
	LBlock* m_pFirst = nullptr;
	LBlock* m_pLast = nullptr;
	int m_nValues = 0;
};

// ----------------------------------------------------------------
// Function:	~LBlock
// Description:	N/A
// ----------------------------------------------------------------
template <typename T>
FQueue<T>::LBlock::~LBlock()
{
	for (int iValue = m_iFirst; iValue < m_iEnd; iValue++)
		FDestruct(Get(iValue));
}

// ----------------------------------------------------------------
// Function:	FQueue
// Description:	N/A
// ----------------------------------------------------------------
template <typename T>
FQueue<T>::FQueue(const FQueue& Other)
{
	for (const LBlock* pBlock = Other.m_pFirst; pBlock != nullptr; pBlock = pBlock->m_pNext)
	{
		for (int iValue = pBlock->m_iFirst; iValue < pBlock->m_iEnd; iValue++)
			Push(pBlock->Get(iValue));
	}
}

// ----------------------------------------------------------------
// Function:	FQueue
// Description:	N/A
// ----------------------------------------------------------------
template <typename T>
FQueue<T>::FQueue(FQueue&& rOther) noexcept
	: m_pFirst(rOther.m_pFirst)
	, m_pLast(rOther.m_pLast)
	, m_nValues(rOther.m_nValues)
{
	rOther.m_pFirst = nullptr;
	rOther.m_pLast = nullptr;
	rOther.m_nValues = 0;
}

// ----------------------------------------------------------------
// Function:	~FQueue
// Description:	N/A
// ----------------------------------------------------------------
template <typename T>
FQueue<T>::~FQueue()
{
	Clear();
}

// ----------------------------------------------------------------
// Function:	Clear
// Description:	N/A
// ----------------------------------------------------------------
template <typename T>
void FQueue<T>::Clear()
{
	while (m_pFirst != nullptr)
	{
		LBlock* pNext = m_pFirst->m_pNext;
		delete m_pFirst;
		m_pFirst = pNext;
	}

	m_pLast = nullptr;
	m_nValues = 0;
}

// ----------------------------------------------------------------
// Function:	Push
// Description:	N/A
// ----------------------------------------------------------------
template <typename T>
void FQueue<T>::Push(const T& Value)
{
	LBlock* pBlock = GetPushBlock();
	FCopyConstruct(pBlock->m_aStorage + sizeof(T) * pBlock->m_iEnd, Value);
	pBlock->m_iEnd++;
	m_nValues++;
}

// ----------------------------------------------------------------
// Function:	Push
// Description:	N/A
// ----------------------------------------------------------------
template <typename T>
void FQueue<T>::Push(T&& Value)
{
	LBlock* pBlock = GetPushBlock();
	FMoveConstruct(pBlock->m_aStorage + sizeof(T) * pBlock->m_iEnd, Value);
	pBlock->m_iEnd++;
	m_nValues++;
}

// ----------------------------------------------------------------
// Function:	Pop
// Description:	N/A
// ----------------------------------------------------------------
template <typename T>
T FQueue<T>::Pop()
{
	F_ASSERT(m_pFirst != nullptr && m_nValues > 0);

	T Value(FMove(m_pFirst->Get(m_pFirst->m_iFirst)));
	FDestruct(m_pFirst->Get(m_pFirst->m_iFirst));
	m_pFirst->m_iFirst++;
	m_nValues--;

	if (m_pFirst->m_iFirst == m_pFirst->m_iEnd)
		PopBlock();

	return Value;
}

// ----------------------------------------------------------------
// Function:	GetFirst
// Description:	N/A
// ----------------------------------------------------------------
template <typename T>
T& FQueue<T>::GetFirst()
{
	F_ASSERT(m_pFirst != nullptr && m_nValues > 0);

	return m_pFirst->Get(m_pFirst->m_iFirst);
}

// ----------------------------------------------------------------
// Function:	GetFirst
// Description:	N/A
// ----------------------------------------------------------------
template <typename T>
const T& FQueue<T>::GetFirst() const
{
	F_ASSERT(m_pFirst != nullptr && m_nValues > 0);

	return m_pFirst->Get(m_pFirst->m_iFirst);
}

// ----------------------------------------------------------------
// Function:	operator =
// Description:	N/A
// ----------------------------------------------------------------
template <typename T>
FQueue<T>& FQueue<T>::operator = (const FQueue& Other)
{
	if (this == &Other)
		return *this;

	FQueue Copy(Other);
	*this = FMove(Copy);

	return *this;
}

// ----------------------------------------------------------------
// Function:	operator =
// Description:	N/A
// ----------------------------------------------------------------
template <typename T>
FQueue<T>& FQueue<T>::operator = (FQueue&& rOther) noexcept
{
	if (this == &rOther)
		return *this;

	Clear();
	m_pFirst = rOther.m_pFirst;
	m_pLast = rOther.m_pLast;
	m_nValues = rOther.m_nValues;
	rOther.m_pFirst = nullptr;
	rOther.m_pLast = nullptr;
	rOther.m_nValues = 0;

	return *this;
}

// ----------------------------------------------------------------
// Function:	GetPushBlock
// Description:	Return a block with room for one more value
// ----------------------------------------------------------------
template <typename T>
typename FQueue<T>::LBlock* FQueue<T>::GetPushBlock()
{
	if (m_pLast != nullptr && m_pLast->m_iEnd < BLOCK_CAPACITY)
		return m_pLast;

	LBlock* pBlock = new LBlock;
	if (m_pLast != nullptr)
		m_pLast->m_pNext = pBlock;
	else
		m_pFirst = pBlock;

	m_pLast = pBlock;

	return pBlock;
}

// ----------------------------------------------------------------
// Function:	PopBlock
// Description:	Remove the empty first block
// ----------------------------------------------------------------
template <typename T>
void FQueue<T>::PopBlock()
{
	F_ASSERT(m_pFirst != nullptr && m_pFirst->m_iFirst == m_pFirst->m_iEnd);

	LBlock* pBlock = m_pFirst;
	m_pFirst = pBlock->m_pNext;
	if (m_pFirst == nullptr)
		m_pLast = nullptr;

	delete pBlock;
}
