// ----------------------------------------------------------------
// File: array.h
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#pragma once

#include <initializer_list>
#include <framework/base/math/math.h>
#include <framework/base/memory/memory.h>

enum
{
	F_ARRAY_INVALID_POSITION = -1
};

// ----------------------------------------------------------------
// Class:		FArray
// Description: Generic array class
// ----------------------------------------------------------------
template <typename T, bool TMemCopy = false, uint TMemAlignment = 0>
class FArray
{
public:
	// Constructs an empty array
	FArray();
	// Constructs a copy of another array
	FArray(const FArray<T, TMemCopy, TMemAlignment>&);
	// Constructs from rvalue reference
	FArray(FArray<T, TMemCopy, TMemAlignment>&&);
	// Constructs a zero length array from user allocated memory
	FArray(void* pMem, int nBytes, bool bAllowHeapGrow);
	// Constructs from initializer_list
	FArray(const std::initializer_list<T>& InitializerList);
	// Deallocates array memory
	~FArray();

	// Initialize array with user allocated memory
	void SetUserMemory(void* pMem, int nBytes, bool bAllowHeapGrow);

	// Insert a new value at the specified index
	void InsertAt(int iIndex, const T& Value);
	// Insert another array the end of this array
	void Append(const T* pValues, int Length);
	// Insert another array the end of this array
	void Append(const FArray<T, TMemCopy, TMemAlignment>& v);
	// Append initializer_list
	void Append(const std::initializer_list<T>& InitializerList);
	// Insert at the end of the array and returns the index to it
	int PushBack(const T& Value);

	// Removes the value at the specified index
	void RemoveAt(int iIndex);
	// Removes the value at the specified index by swapping with the last value and decrementing size. This is fast but does not preserve order
	void RemoveAtSwap(int iIndex);
	// Find the specified value using linear search and call RemoveAt
	bool Remove(const T& Elem);
	// Find the specified value using linear search and call RemoveAtSwap
	bool RemoveSwap(const T& Elem);
	// Removes the last value and return a copy of it
	T PopBack();

	// Clear the array but don't deallocate memory
	void Clear();
	// Clear the array and deallocate memory
	void ClearAndDeallocate();
	// Tries to reduce the capacity to avoid wasting storage
	void OptimizeCapacity();
	// Zero all memory
	void SetMemoryZero();

	// Set array length
	void SetNum(int Num, const T& DefaultValue = T());
	// Increment the length of the array
	void Expand(int n, const T& DefaultValue = T());
	// Decrement the length of the array
	void Shrink(int n);
	// Ensures no reallocation occurs for any size less than the specified
	void Reserve(int Capacity);

	// Find the specified value using linear search. Returns F_ARRAY_INVALID_POSITION if not found
	int Find(const T& v) const;
	// Swap two values in the array
	void Swap(int i0, int i1);
	// Sort array with default < operator
	void Sort();
	// Sort array
	void Sort(bool (*pfnCompare)(const T&, const T&, void*), void* pContext = nullptr);
	// Binary search requires that all values are sorted!
	bool BinarySearch(const T& Value, int* piIndex) const;

	// Returns a reference to the first value
	F_INLINE T& GetFirst();
	// Returns a reference to the last value
	F_INLINE T& GetLast();
	// Returns a reference to the first value
	F_INLINE const T& GetFirst() const;
	// Returns a reference to the last value
	F_INLINE const T& GetLast() const;
	// Returns a pointer to the first value of the array
	F_INLINE const T* GetPtr() const { return m_pData; }
	// Returns a pointer to the first value of the array
	F_INLINE T* GetPtr() { return m_pData; }
	// Returns the number of values in the array
	F_INLINE int GetNum() const { return m_Num; }
	// Returns the size in bytes
	F_INLINE int GetByteSize() const { return m_Num * sizeof(T); }
	// Returns the number of values this array currently can hold
	F_INLINE int GetCapacity() const { return m_Capacity; }
	// Returns true if this array is empty
	F_INLINE bool IsEmpty() const { return m_Num == 0; }
	// Returns true if this array is non-empty
	F_INLINE bool IsNonEmpty() const { return m_Num > 0; }
	// Returns true if the specified index is a valid index
	F_INLINE bool IsValidIndex(int iIndex) const { return iIndex >= 0 && iIndex < m_Num; }

	// Copies the content of another array structure
	void operator = (const FArray<T, TMemCopy, TMemAlignment>&);
	// Moves the content from another array structure
	void operator = (FArray<T, TMemCopy, TMemAlignment>&&);
	// Equality comparison
	bool operator == (const FArray<T, TMemCopy, TMemAlignment>&) const;
	// Inequality comparison
	bool operator != (const FArray<T, TMemCopy, TMemAlignment>& Other) const { return !(*this == Other); }
	// Returns a reference to the i'th value
	F_INLINE T& operator [] (int i);
	// Returns a const reference to the i'th value
	F_INLINE const T& operator [] (int i) const;

	// Compatibility with range-based for loops in C++11
	T* begin() { return GetPtr(); }
	T* end() { return GetPtr() + GetNum(); }
	const T* begin() const { return GetPtr(); }
	const T* end() const { return GetPtr() + GetNum(); }

private:
	void QuickSort(int i0, int i1, bool (*pfnCompare)(const T&, const T&, void*), void* pContext);

	void InternalExpand(int n);
	void InternalShrink(int n);
	void InternalAllocate(int Capacity, bool bAllowShrink = false);
	void InternalDeallocate();

	F_INLINE static void CopyConstruct(T& rDst, const T& Src);
	F_INLINE static void MoveConstruct(T& rDst, T& rSrc);
	F_INLINE static void CopyConstructRange(T* pDst, int iStart, int iEnd, const T& Src);
	F_INLINE static void CopyConstructRange(T* pDst, int iStart, int iEnd, const T* pSrc);
	F_INLINE static void Destruct(T& rValue);
	F_INLINE static void DestructRange(T* pValues, int iStart, int iEnd);

protected:
	// Pointer to first value
	T* m_pData;
	// Current number of values
	uint32 m_Num;
	// Maximum number of values m_pData can hold
	uint32 m_Capacity : 30;
	// Indicates that m_pData is user allocated
	uint32 m_bUserAllocated : 1;
	// If user allocated, array may grow beyond user memory by switching to heap memory
	uint32 m_bUserAllowHeapGrow : 1;
};

// ----------------------------------------------------------------
// Function:	FArray
// Description: N/A
// ----------------------------------------------------------------
template <typename T, bool TMemCopy, uint TMemAlignment>
FArray<T, TMemCopy, TMemAlignment>::FArray()
{
	m_Num = 0;
	m_Capacity = 0;
	m_pData = nullptr;
	m_bUserAllocated = false;
	m_bUserAllowHeapGrow = false;
}

// ----------------------------------------------------------------
// Function:	FArray
// Description: N/A
// ----------------------------------------------------------------
template <typename T, bool TMemCopy, uint TMemAlignment>
FArray<T, TMemCopy, TMemAlignment>::FArray(const FArray<T, TMemCopy, TMemAlignment>& Other) : FArray()
{
	operator = (Other);
}

// ----------------------------------------------------------------
// Function:	FArray
// Description: N/A
// ----------------------------------------------------------------
template <typename T, bool TMemCopy, uint TMemAlignment>
FArray<T, TMemCopy, TMemAlignment>::FArray(FArray<T, TMemCopy, TMemAlignment>&& rOther) : FArray()
{
	operator = (FRValueCast(rOther));
}

// ----------------------------------------------------------------
// Function:	FArray
// Description: N/A
// ----------------------------------------------------------------
template <typename T, bool TMemCopy, uint TMemAlignment>
FArray<T, TMemCopy, TMemAlignment>::FArray(void* pMem, int nBytes, bool bAllowHeapGrow) : FArray()
{
	SetUserMemory(pMem, nBytes, bAllowHeapGrow);
}

// ----------------------------------------------------------------
// Function:	FArray
// Description: N/A
// ----------------------------------------------------------------
template <typename T, bool TMemCopy, uint TMemAlignment>
FArray<T, TMemCopy, TMemAlignment>::FArray(const std::initializer_list<T>& InitializerList) : FArray()
{
	Append(InitializerList);
}

// ----------------------------------------------------------------
// Function:	~FArray
// Description: N/A
// ----------------------------------------------------------------
template <typename T, bool TMemCopy, uint TMemAlignment>
FArray<T, TMemCopy, TMemAlignment>::~FArray()
{
	ClearAndDeallocate();
}

// ----------------------------------------------------------------
// Function:	SetUserMemory
// Description: N/A
// ----------------------------------------------------------------
template <typename T, bool TMemCopy, uint TMemAlignment>
void FArray<T, TMemCopy, TMemAlignment>::SetUserMemory(void* pMem, int nBytes, bool bAllowHeapGrow)
{
	ClearAndDeallocate();

	m_pData = (T*)pMem;
	m_Capacity = nBytes / sizeof(T);
	m_bUserAllocated = true;
	m_bUserAllowHeapGrow = bAllowHeapGrow;
}

// ----------------------------------------------------------------
// Function:	InsertAt
// Description: N/A
// ----------------------------------------------------------------
template <typename T, bool TMemCopy, uint TMemAlignment>
void FArray<T, TMemCopy, TMemAlignment>::InsertAt(int iIndex, const T& Value)
{
	InternalExpand(1);
	F_ASSERT(IsValidIndex(iIndex));

	if (m_Num == 1)
	{
		// First
		CopyConstruct(m_pData[0], Value);
	}
	else if (iIndex == m_Num - 1)
	{
		// Last
		CopyConstruct(m_pData[m_Num - 1], Value);
	}
	else if (m_Num > 1)
	{
		CopyConstruct(m_pData[m_Num - 1], m_pData[m_Num - 2]); // TODO: Can this be a move?

		for (int i = m_Num - 3; i >= iIndex; i--)
			FMove(m_pData[i + 1], m_pData[i]);

		Destruct(m_pData[iIndex]);
		CopyConstruct(m_pData[iIndex], Value);
	}
}

// ----------------------------------------------------------------
// Function:	Append
// Description: N/A
// ----------------------------------------------------------------
template <typename T, bool TMemCopy, uint TMemAlignment>
void FArray<T, TMemCopy, TMemAlignment>::Append(const T* pValues, int Length)
{
	InternalExpand(Length);
	CopyConstructRange(m_pData, m_Num - Length, m_Num, pValues);
}

// ----------------------------------------------------------------
// Function:	Append
// Description: N/A
// ----------------------------------------------------------------
template <typename T, bool TMemCopy, uint TMemAlignment>
void FArray<T, TMemCopy, TMemAlignment>::Append(const FArray<T, TMemCopy, TMemAlignment>& v)
{
	Append(v.GetPtr(), v.GetNum());
}

// ----------------------------------------------------------------
// Function:	Append
// Description: N/A
// ----------------------------------------------------------------
template <typename T, bool TMemCopy, uint TMemAlignment>
void FArray<T, TMemCopy, TMemAlignment>::Append(const std::initializer_list<T>& InitializerList)
{
	if (InitializerList.size() > 0)
		Append(InitializerList.begin(), InitializerList.size());
}

// ----------------------------------------------------------------
// Function:	PushBack
// Description: N/A
// ----------------------------------------------------------------
template <typename T, bool TMemCopy, uint TMemAlignment>
int FArray<T, TMemCopy, TMemAlignment>::PushBack(const T& Value)
{
	Expand(1, Value);
	return m_Num - 1;
}

// ----------------------------------------------------------------
// Function:	RemoveAt
// Description: N/A
// ----------------------------------------------------------------
template <typename T, bool TMemCopy, uint TMemAlignment>
void FArray<T, TMemCopy, TMemAlignment>::RemoveAt(int iIndex)
{
	F_ASSERT(IsValidIndex(iIndex));

	for (int i = iIndex; i < m_Num - 1; i++)
		FMove(m_pData[i], m_pData[i + 1]);

	Shrink(1);
}

// ----------------------------------------------------------------
// Function:	RemoveAtSwap
// Description: O(1) erase. Does not preserve order!
// ----------------------------------------------------------------
template <typename T, bool TMemCopy, uint TMemAlignment>
void FArray<T, TMemCopy, TMemAlignment>::RemoveAtSwap(int iIndex)
{
	F_ASSERT(IsValidIndex(iIndex));

	if (iIndex != m_Num - 1)
		FMove(m_pData[iIndex], m_pData[m_Num - 1]);

	Shrink(1);
}

// ----------------------------------------------------------------
// Function:	Remove
// Description: N/A
// ----------------------------------------------------------------
template <typename T, bool TMemCopy, uint TMemAlignment>
bool FArray<T, TMemCopy, TMemAlignment>::Remove(const T& Elem)
{
	for (int i = 0; i < m_Num; i++)
	{
		if (m_pData[i] == Elem)
		{
			RemoveAt(i);
			return true;
		}
	}

	return false;
}

// ----------------------------------------------------------------
// Function:	RemoveSwap
// Description: N/A
// ----------------------------------------------------------------
template <typename T, bool TMemCopy, uint TMemAlignment>
bool FArray<T, TMemCopy, TMemAlignment>::RemoveSwap(const T& Elem)
{
	for (int i = 0; i < m_Num; i++)
	{
		if (m_pData[i] == Elem)
		{
			RemoveAtSwap(i);
			return true;
		}
	}

	return false;
}

// ----------------------------------------------------------------
// Function:	PopBack
// Description: N/A
// ----------------------------------------------------------------
template <typename T, bool TMemCopy, uint TMemAlignment>
T FArray<T, TMemCopy, TMemAlignment>::PopBack()
{
	F_ASSERT(m_Num > 0);
	const T Last = m_pData[m_Num - 1]; // TODO: Move?
	Shrink(1);
	return Last;
}

// ----------------------------------------------------------------
// Function:	Clear
// Description: N/A
// ----------------------------------------------------------------
template <typename T, bool TMemCopy, uint TMemAlignment>
void FArray<T, TMemCopy, TMemAlignment>::Clear()
{
	DestructRange(m_pData, 0, m_Num);
	m_Num = 0;
}

// ----------------------------------------------------------------
// Function:	ClearAndDeallocate
// Description: N/A
// ----------------------------------------------------------------
template <typename T, bool TMemCopy, uint TMemAlignment>
void FArray<T, TMemCopy, TMemAlignment>::ClearAndDeallocate()
{
	Clear();
	InternalDeallocate();
}

// ----------------------------------------------------------------
// Function:	OptimizeCapacity
// Description: N/A
// ----------------------------------------------------------------
template <typename T, bool TMemCopy, uint TMemAlignment>
void FArray<T, TMemCopy, TMemAlignment>::OptimizeCapacity()
{
	InternalAllocate(m_Num, true);
}

// ----------------------------------------------------------------
// Function:	SetMemoryZero
// Description: N/A
// ----------------------------------------------------------------
template <typename T, bool TMemCopy, uint TMemAlignment>
void FArray<T, TMemCopy, TMemAlignment>::SetMemoryZero()
{
	if (TMemCopy)
		FMemory::Zero(GetPtr(), GetByteSize());
	else
		F_BREAKPOINT; // Will not zero non-POD array
}

// ----------------------------------------------------------------
// Function:	SetNum
// Description: N/A
// ----------------------------------------------------------------
template <typename T, bool TMemCopy, uint TMemAlignment>
void FArray<T, TMemCopy, TMemAlignment>::SetNum(int Num, const T& DefaultValue)
{
	F_ASSERT(Num >= 0);

	if (Num > m_Num)
		Expand(Num - m_Num, DefaultValue);
	else if (Num < m_Num)
		Shrink(m_Num - Num);
}

// ----------------------------------------------------------------
// Function:	Expand
// Description: N/A
// ----------------------------------------------------------------
template <typename T, bool TMemCopy, uint TMemAlignment>
void FArray<T, TMemCopy, TMemAlignment>::Expand(int n, const T& DefaultValue)
{
	F_ASSERT(n > 0);
	InternalExpand(n);
	CopyConstructRange(m_pData, m_Num - n, m_Num, DefaultValue);
}

// ----------------------------------------------------------------
// Function:	Shrink
// Description: N/A
// ----------------------------------------------------------------
template <typename T, bool TMemCopy, uint TMemAlignment>
void FArray<T, TMemCopy, TMemAlignment>::Shrink(int n)
{
	F_ASSERT(n > 0 && n <= m_Num);
	DestructRange(m_pData, m_Num - n, m_Num);
	InternalShrink(n);
}

// ----------------------------------------------------------------
// Function:	Reserve
// Description: N/A
// ----------------------------------------------------------------
template <typename T, bool TMemCopy, uint TMemAlignment>
void FArray<T, TMemCopy, TMemAlignment>::Reserve(int Capacity)
{
	InternalAllocate(Capacity);
}

// ----------------------------------------------------------------
// Function:	Find
// Description: N/A
// ----------------------------------------------------------------
template <typename T, bool TMemCopy, uint TMemAlignment>
int FArray<T, TMemCopy, TMemAlignment>::Find(const T& v) const
{
	for (int i = 0; i < GetNum(); i++)
		if (m_pData[i] == v)
			return i;

	return F_ARRAY_INVALID_POSITION;
}

// ----------------------------------------------------------------
// Function:	Swap
// Description: N/A
// ----------------------------------------------------------------
template <typename T, bool TMemCopy, uint TMemAlignment>
void FArray<T, TMemCopy, TMemAlignment>::Swap(int i0, int i1)
{
	F_ASSERT(IsValidIndex(i0) && IsValidIndex(i1));

	if (i0 != i1)
		FSwap(m_pData[i0], m_pData[i1]);
}

// ----------------------------------------------------------------
// Function:	Sort
// Description: N/A
// ----------------------------------------------------------------
template <typename T, bool TMemCopy, uint TMemAlignment>
void FArray<T, TMemCopy, TMemAlignment>::Sort()
{
	Sort([](const T& A, const T& B, void*) { return A < B; }, nullptr);
}

// ----------------------------------------------------------------
// Function:	Sort
// Description: N/A
// ----------------------------------------------------------------
template <typename T, bool TMemCopy, uint TMemAlignment>
void FArray<T, TMemCopy, TMemAlignment>::Sort(bool (*pfnLessThan)(const T&, const T&, void*), void* pContext)
{
	QuickSort(0, m_Num - 1, pfnLessThan, pContext);
}

// ----------------------------------------------------------------
// Function:	BinarySearch
// Description: N/A
// ----------------------------------------------------------------
template <typename T, bool TMemCopy, uint TMemAlignment>
bool FArray<T, TMemCopy, TMemAlignment>::BinarySearch(const T& Value, int* piIndex) const
{
	const int nLength = GetNum();
	int iHigh = nLength;
	int iLow = 0;
	int iMid;

	while (iLow < iHigh)
	{
		iMid = (iLow + iHigh) / 2;

		if (m_pData[iMid] < Value)
			iLow = iMid + 1;
		else
			iHigh = iMid;
	}

	if (piIndex)
		*piIndex = iLow;

	return iLow < nLength && m_pData[iLow] == Value;
}


// ----------------------------------------------------------------
// Function:	GetFirst
// Description: N/A
// ----------------------------------------------------------------
template <typename T, bool TMemCopy, uint TMemAlignment>
T& FArray<T, TMemCopy, TMemAlignment>::GetFirst()
{
	F_ASSERT(m_Num > 0);
	return m_pData[0];
}

// ----------------------------------------------------------------
// Function:	GetFirst
// Description: N/A
// ----------------------------------------------------------------
template <typename T, bool TMemCopy, uint TMemAlignment>
const T& FArray<T, TMemCopy, TMemAlignment>::GetFirst() const
{
	F_ASSERT(m_Num > 0);
	return m_pData[0];
}

// ----------------------------------------------------------------
// Function:	GetLast
// Description: N/A
// ----------------------------------------------------------------
template <typename T, bool TMemCopy, uint TMemAlignment>
T& FArray<T, TMemCopy, TMemAlignment>::GetLast()
{
	F_ASSERT(m_Num > 0);
	return m_pData[m_Num - 1];
}

// ----------------------------------------------------------------
// Function:	GetLast
// Description: N/A
// ----------------------------------------------------------------
template <typename T, bool TMemCopy, uint TMemAlignment>
const T& FArray<T, TMemCopy, TMemAlignment>::GetLast() const
{
	F_ASSERT(m_Num > 0);
	return m_pData[m_Num - 1];
}

// ----------------------------------------------------------------
// Function:	operator =
// Description: N/A
// ----------------------------------------------------------------
template <typename T, bool TMemCopy, uint TMemAlignment>
void FArray<T, TMemCopy, TMemAlignment>::operator = (const FArray<T, TMemCopy, TMemAlignment>& Other)
{
	if (this != &Other)
	{
		Clear();
		Append(Other);
	}
}

// ----------------------------------------------------------------
// Function:	operator =
// Description: N/A
// ----------------------------------------------------------------
template <typename T, bool TMemCopy, uint TMemAlignment>
void FArray<T, TMemCopy, TMemAlignment>::operator = (FArray<T, TMemCopy, TMemAlignment>&& rOther)
{
	if (this != &rOther)
	{
		if (m_bUserAllocated || rOther.m_bUserAllocated)
		{
			// Cannot safely move from user allocated memory so copy instead
			return operator = ((const FArray<T, TMemCopy, TMemAlignment>&)rOther);
		}

		ClearAndDeallocate();

		m_Num = rOther.m_Num;
		m_pData = rOther.m_pData;
		m_Capacity = rOther.m_Capacity;

		rOther.m_Num = 0;
		rOther.m_Capacity = 0;
		rOther.m_pData = nullptr;
	}
}

// ----------------------------------------------------------------
// Function:	operator ==
// Description: N/A
// ----------------------------------------------------------------
template <typename T, bool TMemCopy, uint TMemAlignment>
bool FArray<T, TMemCopy, TMemAlignment>::operator == (const FArray<T, TMemCopy, TMemAlignment>& v) const
{
	if (m_Num != v.m_Num)
		return false;

	for (int i = 0; i < m_Num; i++)
	{
		if (m_pData[i] != v.m_pData[i])
			return false;
	}

	return true;
}

// ----------------------------------------------------------------
// Function:	operator []
// Description: N/A
// ----------------------------------------------------------------
template <typename T, bool TMemCopy, uint TMemAlignment>
T& FArray<T, TMemCopy, TMemAlignment>::operator [] (int i)
{
	F_ASSERT(IsValidIndex(i));
	return m_pData[i];
}

// ----------------------------------------------------------------
// Function:	operator []
// Description: N/A
// ----------------------------------------------------------------
template <typename T, bool TMemCopy, uint TMemAlignment>
const T& FArray<T, TMemCopy, TMemAlignment>::operator [] (int i) const
{
	F_ASSERT(IsValidIndex(i));
	return m_pData[i];
}

// ----------------------------------------------------------------
// Function:	QuickSort
// Description: N/A
// ----------------------------------------------------------------
template <typename T, bool TMemCopy, uint TMemAlignment>
void FArray<T, TMemCopy, TMemAlignment>::QuickSort(int i0, int i1, bool (*pfnLessThan)(const T&, const T&, void*), void* pContext)
{
	while (i1 > i0)
	{
		// Pick pivot value
		const int iMid = (i0 + i1) >> 1;
		const T& Low = m_pData[i0];
		const T& Mid = m_pData[iMid];
		const T& High = m_pData[i1];

		int iPivot;
		int iSplit = i0;

		if (pfnLessThan(Low, Mid, pContext))
		{
			if (pfnLessThan(High, Low, pContext))
				iPivot = i0;
			else if (pfnLessThan(High, Mid, pContext))
				iPivot = i1;
			else
				iPivot = iMid;
		}
		else
		{
			if (pfnLessThan(High, Mid, pContext))
				iPivot = iMid;
			else if (pfnLessThan(High, Low, pContext))
				iPivot = i1;
			else
				iPivot = i0;
		}

		// Split
		Swap(iPivot, i1);
		for (int i = i0; i < i1; i++)
		{
			if (pfnLessThan(m_pData[i], m_pData[i1], pContext))
				Swap(i, iSplit++);
		}
		Swap(iSplit, i1);

		// Sort
		QuickSort(i0, iSplit - 1, pfnLessThan, pContext);

		i0 = iSplit + 1; // QuickSort(iSplit + 1, i1);
	}
}

// ----------------------------------------------------------------
// Function:	InternalExpand
// Description: N/A
// ----------------------------------------------------------------
template <typename T, bool TMemCopy, uint TMemAlignment>
void FArray<T, TMemCopy, TMemAlignment>::InternalExpand(int n)
{
	F_ASSERT(n >= 0);

	const int NewNum = m_Num + n;
	if (NewNum > m_Capacity)
	{
		const int NewCapacity = FMax(8, FMath::RoundNextPow2(NewNum));
		InternalAllocate(NewCapacity);
	}

	m_Num = NewNum;
}

// ----------------------------------------------------------------
// Function:	InternalShrink
// Description: N/A
// ----------------------------------------------------------------
template <typename T, bool TMemCopy, uint TMemAlignment>
void FArray<T, TMemCopy, TMemAlignment>::InternalShrink(int n)
{
	F_ASSERT(n >= 0 && n <= m_Num);
	m_Num -= n;
}

// ----------------------------------------------------------------
// Function:	InternalAllocate
// Description: N/A
// ----------------------------------------------------------------
template <typename T, bool TMemCopy, uint TMemAlignment>
void FArray<T, TMemCopy, TMemAlignment>::InternalAllocate(int Capacity, bool bAllowShrink)
{
	F_ASSERT(Capacity >= m_Num);

	if (Capacity <= m_Capacity)
	{
		if (m_bUserAllocated || !bAllowShrink || Capacity == m_Capacity)
			return;
	}
	else if (m_bUserAllocated && !m_bUserAllowHeapGrow)
		F_ERROR_OUTOFMEMORY;

	if (Capacity > 0)
	{
		T* pData;

		// Allocate new memory
		if (TMemAlignment > 0)
			pData = (T*)FMemory::AllocAligned(sizeof(T) * Capacity, TMemAlignment);
		else
			pData = (T*)FMemory::Alloc(sizeof(T) * Capacity);

		if (m_pData)
		{
			// Move existing values
			F_ASSUME(m_Num <= Capacity);
			for (int i = 0; i < m_Num; i++)
			{
				MoveConstruct(pData[i], m_pData[i]);
				Destruct(m_pData[i]);
			}

			// Free	old memory
			InternalDeallocate();
		}

		m_pData = pData;
	}
	else
	{
		ClearAndDeallocate();
	}

	m_Capacity = Capacity;
}

// ----------------------------------------------------------------
// Function:	InternalDeallocate
// Description: N/A
// ----------------------------------------------------------------
template <typename T, bool TMemCopy, uint TMemAlignment>
void FArray<T, TMemCopy, TMemAlignment>::InternalDeallocate()
{
	if (m_pData && !m_bUserAllocated)
	{
		if (TMemAlignment > 0)
			FMemory::FreeAligned(m_pData);
		else
			FMemory::Free(m_pData);
	}

	m_pData = nullptr;
	m_Capacity = 0;
	m_bUserAllocated = false;
	m_bUserAllowHeapGrow = false;
}

// ----------------------------------------------------------------
// Function:	CopyConstruct
// Description: N/A
// ----------------------------------------------------------------
template <typename T, bool TMemCopy, uint TMemAlignment>
void FArray<T, TMemCopy, TMemAlignment>::CopyConstruct(T& rDst, const T& Src)
{
	if (TMemCopy)
		rDst = Src;
	else
		FCopyConstruct(rDst, Src);
}

// ----------------------------------------------------------------
// Function:	MoveConstruct
// Description: N/A
// ----------------------------------------------------------------
template <typename T, bool TMemCopy, uint TMemAlignment>
void FArray<T, TMemCopy, TMemAlignment>::MoveConstruct(T& rDst, T& rSrc)
{
	if (TMemCopy)
		rDst = rSrc;
	else
		FMoveConstruct(rDst, rSrc);
}

// ----------------------------------------------------------------
// Function:	CopyConstructRange
// Description: N/A
// ----------------------------------------------------------------
template <typename T, bool TMemCopy, uint TMemAlignment>
void FArray<T, TMemCopy, TMemAlignment>::CopyConstructRange(T* pPtr, int iStart, int iEnd, const T& Value)
{
	if (TMemCopy)
	{
		for (int i = iStart; i < iEnd; i++)
			pPtr[i] = Value;
	}
	else
	{
		for (int i = iStart; i < iEnd; i++)
			FCopyConstruct(pPtr[i], Value);
	}
}

// ----------------------------------------------------------------
// Function:	CopyConstructRange
// Description: N/A
// ----------------------------------------------------------------
template <typename T, bool TMemCopy, uint TMemAlignment>
void FArray<T, TMemCopy, TMemAlignment>::CopyConstructRange(T* pPtr, int iStart, int iEnd, const T* pValues)
{
	if (TMemCopy)
	{
		FMemory::Copy(pPtr + iStart, pValues, sizeof(T)*(iEnd - iStart));
	}
	else
	{
		for (int i = iStart; i < iEnd; i++)
			FCopyConstruct(pPtr[i], pValues[i - iStart]);
	}
}

// ----------------------------------------------------------------
// Function:	Destruct
// Description: N/A
// ----------------------------------------------------------------
template <typename T, bool TMemCopy, uint TMemAlignment>
void FArray<T, TMemCopy, TMemAlignment>::Destruct(T& rValues)
{
	if (!TMemCopy)
		FDestruct(rValues);
}

// ----------------------------------------------------------------
// Function:	Destruct
// Description: N/A
// ----------------------------------------------------------------
template <typename T, bool TMemCopy, uint TMemAlignment>
void FArray<T, TMemCopy, TMemAlignment>::DestructRange(T* pValues, int iStart, int iEnd)
{
	if (!TMemCopy)
	{
		for (int i = iStart; i < iEnd; i++)
			FDestruct(pValues[i]);
	}
}

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

// ----------------------------------------------------------------
// Class:		FArrayInplace
// Description: Array using inplace memory (stack)
// ----------------------------------------------------------------
template <typename T, int TCapacity, bool THeapGrow = false, bool TMemCopy = false>
class FArrayInplace : public FArray<T, TMemCopy>
{
public:
	FArrayInplace() : FArray<T, TMemCopy>(m_aStaticData, sizeof(m_aStaticData), THeapGrow) { }
	FArrayInplace(const FArrayInplace<T, TCapacity, THeapGrow, TMemCopy>& Other);
	FArrayInplace(const std::initializer_list<T>& InitializerList);
	FArrayInplace(FArrayInplace<T, TCapacity, THeapGrow, TMemCopy>&&);
	~FArrayInplace() { FArray<T, TMemCopy>::ClearAndDeallocate(); }

	void operator = (const FArrayInplace<T, TCapacity, THeapGrow, TMemCopy>& v) { FArray<T, TMemCopy>::operator = (v); }
	void operator = (FArrayInplace<T, TCapacity, THeapGrow, TMemCopy>&& v) { FArray<T, TMemCopy>::operator = (FRValueCast(v)); }

private:
	uint8 m_aStaticData[TCapacity * sizeof(T)];
};

// ----------------------------------------------------------------
// Function:	FArrayInplace
// Description: N/A
// ----------------------------------------------------------------
template <typename T, int TCapacity, bool THeapGrow, bool TMemCopy>
FArrayInplace<T, TCapacity, THeapGrow, TMemCopy>::FArrayInplace(const FArrayInplace<T, TCapacity, THeapGrow, TMemCopy>& Other)
	: FArray<T, TMemCopy>(m_aStaticData, sizeof(m_aStaticData), THeapGrow)
{
	*this = Other;
}

// ----------------------------------------------------------------
// Function:	FArrayInplace
// Description: N/A
// ----------------------------------------------------------------
template <typename T, int TCapacity, bool THeapGrow, bool TMemCopy>
FArrayInplace<T, TCapacity, THeapGrow, TMemCopy>::FArrayInplace(const std::initializer_list<T>& InitializerList)
	: FArray<T, TMemCopy>(m_aStaticData, sizeof(m_aStaticData), THeapGrow)
{
	this->Append(InitializerList);
}

// ----------------------------------------------------------------
// Function:	FArrayInplace
// Description: N/A
// ----------------------------------------------------------------
template <typename T, int TCapacity, bool THeapGrow, bool TMemCopy>
FArrayInplace<T, TCapacity, THeapGrow, TMemCopy>::FArrayInplace(FArrayInplace<T, TCapacity, THeapGrow, TMemCopy>&& rOther)
{
	if (rOther.m_bUserAllocated)
	{
		// Copy stack allocated array
		FArray<T, TMemCopy>(m_aStaticData, sizeof(m_aStaticData), THeapGrow);
		*this = rOther;
	}
	else
	{
		// Move heap allocated array
		FArray<T, TMemCopy>::m_Num = rOther.m_Num;
		FArray<T, TMemCopy>::m_pData = rOther.m_pData;
		FArray<T, TMemCopy>::m_Capacity = rOther.m_Capacity;
		FArray<T, TMemCopy>::m_bUserAllocated = rOther.m_bUserAllocated;
		FArray<T, TMemCopy>::m_bUserAllowHeapGrow = rOther.m_bUserAllowHeapGrow;
	}

	rOther.m_Num = 0;
	rOther.m_Capacity = 0;
	rOther.m_pData = nullptr;
}

// Define POD variations
template <typename T, uint TMemAlignment = 0> using FArrayPOD = FArray<T, true, TMemAlignment>;
template <typename T, int TCapacity, bool THeapGrow = false> using FArrayInplacePOD = FArrayInplace<T, TCapacity, THeapGrow, true>;

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

// ----------------------------------------------------------------
// Class:		FFixedArray
// Description: Array with fixed size. I don't like this, remove!
// ----------------------------------------------------------------
template <typename T>
class FFixedArray
{
public:
	FFixedArray()
	{
		m_Num = 0;
		m_pData = nullptr;
	}

	FFixedArray(int Length)
	{
		m_Num = 0;
		m_pData = nullptr;

		SetNum(Length);
	}

	~FFixedArray()
	{
		delete [] m_pData;
	}

	void SetNum(int Length)
	{
		delete [] m_pData;

		m_Num = Length;
		m_pData = new T [Length];
	}

	F_INLINE T* GetPtr() { return m_pData; }
	F_INLINE int GetNum() const { return m_Num; }
	F_INLINE const T* GetPtr() const { return m_pData; }
	F_INLINE T& operator [] (int i) { F_ASSERT(IsValidIndex(i)); return m_pData[i]; }
	F_INLINE const T& operator [] (int i) const { F_ASSERT(IsValidIndex(i)); return m_pData[i]; }
	F_INLINE bool IsValidIndex(int iIndex) const { return iIndex >= 0 && iIndex < m_Num; }

private:
	FFixedArray(const FFixedArray<T>& v) = delete;
	void operator = (const FFixedArray<T>&) = delete;

	T* m_pData;
	int32 m_Num;
};
