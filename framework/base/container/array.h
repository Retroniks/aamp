// ----------------------------------------------------------------
// File: array.h
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#pragma once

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
template <typename T, bool TMemCopy = false>
class FArray
{
public:
	// Constructs an empty array
	FArray();
	// Constructs with the specified length and default value
	FArray(int Num, T DefaultValue = T());
	// Constructs a copy of another array
	FArray(const FArray<T, TMemCopy>&);
	// Constructs a from a rvalue reference
	FArray(FArray<T, TMemCopy>&&);
	// Constructs a zero length array from user allocated memory
	FArray(void* pMem, int nBytes, bool bAllowHeapGrow);
	// Deallocates array memory
	~FArray();

	// Initialize array with user allocated memory
	void ConstructUserMemory(void* pMem, int nBytes, bool bAllowHeapGrow);

	// Insert an element at the specified index
	void InsertAt(int iIndex, const T& Element);
	// Insert at the end of the array and returns the index to it
	int PushBack(const T& Element);
	// Insert another array the end of this array
	void Append(const T* pElements, int Length);
	// Insert another array the end of this array
	void Append(const FArray<T, TMemCopy>& v);

	// Removes the element at the specified index
	void RemoveAt(int32 iIndex);
	// Removes the element at the specified index by swapping with the last element and decrementing size. This is fast but does not preserve order
	void RemoveAtSwap(int32 iIndex);
	// Find the specified element using linear search and call RemoveAt
	bool Remove(const T& Elem);
	// Find the specified element using linear search and call RemoveAtSwap
	bool RemoveSwap(const T& Elem);
	// Removes the last element and return a copy of it
	T PopBack();

	// Clear the array but don't deallocate memory
	void Clear();
	// Clear the array and deallocate memory
	void ClearAndDeallocate();
	// Zero all memory
	void SetMemoryZero();

	// Tries to reduce the capacity to avoid wasting storage
	void OptimizeCapacity();
	// Find the specified element using linear search. Returns F_ARRAY_INVALID_POSITION if not found
	int Find(const T& v) const;
	// Sort array
	void Sort(bool (*pfnCompare)(const T&, const T&, void*), void* pContext = nullptr);
	// Swap two values in the array
	void Swap(int i0, int i1);
	// Binary search requires that all elements are sorted!
	bool BinarySearch(const T& Value, int* piIndex) const;

	// Set array length
	void SetNum(int Num, T DefaultValue = T());
	// Increment the length of the array
	void Expand(int n);
	// Decrement the length of the array
	void Shrink(int n);
	// Ensures no reallocation occurs for any size less than the specified
	void Reserve(int Capacity);

	// Copies the content of another array structure
	void operator = (const FArray<T, TMemCopy>&);
	// Equality comparison
	bool operator == (const FArray<T, TMemCopy>&) const;
	// Inequality comparison
	bool operator != (const FArray<T, TMemCopy>& Other) const { return !(*this == Other); }
	// Returns a reference to the i'th element
	F_FORCEINLINE T& operator [] (int i);
	// Returns a const reference to the i'th element
	F_FORCEINLINE const T& operator [] (int i) const;

	// Returns a reference to the first element
	F_FORCEINLINE T& GetFirst();
	// Returns a reference to the last element
	F_FORCEINLINE T& GetLast();
	// Returns a reference to the first element
	F_FORCEINLINE const T& GetFirst() const;
	// Returns a reference to the last element
	F_FORCEINLINE const T& GetLast() const;
	// Returns a pointer to the first element of the array
	F_FORCEINLINE const T* GetPtr() const { return m_pData; }
	// Returns a pointer to the first element of the array
	F_FORCEINLINE T* GetPtr() { return m_pData; }
	// Returns the number of elements in the array
	F_FORCEINLINE int GetNum() const { return m_Num; }
	// Returns the size in bytes
	F_FORCEINLINE int GetByteSize() const { return m_Num * sizeof(T); }
	// Returns the number of elements this array currently can hold
	F_FORCEINLINE int GetCapacity() const { return m_Capacity; }
	// Returns true if this array is empty
	F_FORCEINLINE bool IsEmpty() const { return m_Num == 0; }
	// Returns true if this array is non-empty
	F_FORCEINLINE bool IsNonEmpty() const { return m_Num > 0; }
	// Returns true if the specified index is a valid index
	F_FORCEINLINE bool IsValidIndex(int iIndex) const { return iIndex >= 0 && iIndex < m_Num; }

	// Compatibility with range-based for loops in C++11
	T* begin() { return GetPtr(); }
	T* end() { return GetPtr() + GetNum(); }
	const T* begin() const { return GetPtr(); }
	const T* end() const { return GetPtr() + GetNum(); }

private:
	F_FORCEINLINE int GetCapacityFromLength(int Size);
	F_FORCEINLINE void Construct(T* pPtr, int iIndex, const T& Value);
	F_FORCEINLINE void ConstructRange(T* pPtr, int iStart, int iEnd, const T& Value);
	F_FORCEINLINE void ConstructRange(T* pPtr, int iStart, int iEnd, const T* pValues);
	F_FORCEINLINE void Destruct(T* pPtr, int iIndex);
	F_FORCEINLINE void DestructRange(T* pPtr, int iStart, int iEnd);
	F_FORCEINLINE void Copy(T& rDst, const T& rSrc);

	void QuickSort(int i0, int i1, bool (*pfnCompare)(const T&, const T&, void*), void* pContext);

	void InternalExpand(int n);
	void InternalShrink(int n);
	void InternalAllocate(int Capacity, bool bAllowShrink = false);

protected:
	// Pointer to first element
	T* m_pData;
	// Current number of elements
	uint32 m_Num;
	// Maximum number of elements m_pData can hold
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
template <typename T, bool TMemCopy>
FArray<T, TMemCopy>::FArray()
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
template <typename T, bool TMemCopy>
FArray<T, TMemCopy>::FArray(int Num, T DefaultValue)
{
	m_Num = 0;
	m_Capacity = 0;
	m_pData = nullptr;
	m_bUserAllocated = false;
	m_bUserAllowHeapGrow = false;

	SetNum(Num, DefaultValue);
}

// ----------------------------------------------------------------
// Function:	FArray
// Description: N/A
// ----------------------------------------------------------------
template <typename T, bool TMemCopy>
FArray<T, TMemCopy>::FArray(const FArray<T, TMemCopy>& Other)
{
	m_Num = Other.m_Num;
	m_Capacity = Other.m_Num;
	m_bUserAllocated = false;
	m_bUserAllowHeapGrow = false;

	if (m_Capacity > 0)
	{
		m_pData	= (T*)new int8 [sizeof(T) * m_Capacity];
		ConstructRange(m_pData, 0, m_Num, Other.m_pData);
	}
	else
		m_pData = nullptr;
}

// ----------------------------------------------------------------
// Function:	FArray
// Description: N/A
// ----------------------------------------------------------------
template <typename T, bool TMemCopy>
FArray<T, TMemCopy>::FArray(FArray<T, TMemCopy>&& rOther)
{
	m_Num = rOther.m_Num;
	m_pData = rOther.m_pData;
	m_Capacity = rOther.m_Capacity;
	m_bUserAllocated = rOther.m_bUserAllocated;
	m_bUserAllowHeapGrow = rOther.m_bUserAllowHeapGrow;

	rOther.m_Num = 0;
	rOther.m_Capacity = 0;
	rOther.m_pData = nullptr;
}

// ----------------------------------------------------------------
// Function:	FArray
// Description: N/A
// ----------------------------------------------------------------
template <typename T, bool TMemCopy>
FArray<T, TMemCopy>::FArray(void* pMem, int nBytes, bool bAllowHeapGrow)
{
	m_Num = 0;
	m_Capacity = 0;
	m_pData = nullptr;
	m_bUserAllocated = false;
	m_bUserAllowHeapGrow = false;

	ConstructUserMemory(pMem, nBytes, bAllowHeapGrow);
}

// ----------------------------------------------------------------
// Function:	~FArray
// Description: N/A
// ----------------------------------------------------------------
template <typename T, bool TMemCopy>
FArray<T, TMemCopy>::~FArray()
{
	ClearAndDeallocate();
}

// ----------------------------------------------------------------
// Function:	ConstructUserMemory
// Description: N/A
// ----------------------------------------------------------------
template <typename T, bool TMemCopy>
void FArray<T, TMemCopy>::ConstructUserMemory(void* pMem, int nBytes, bool bAllowHeapGrow)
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
template <typename T, bool TMemCopy>
void FArray<T, TMemCopy>::InsertAt(int iIndex, const T& Element)
{
	InternalExpand(1);
	F_ASSERT(IsValidIndex(iIndex));

	if (m_Num > 1)
	{
		Construct(m_pData, m_Num-1, m_pData[m_Num-2]);

		for (int i = m_Num - 3; i >= iIndex; i--)
			Copy(m_pData[i+1], m_pData[i]);

		Copy(m_pData[iIndex], Element);
	}
	else
		Construct(m_pData, 0, Element);
}

// ----------------------------------------------------------------
// Function:	PushBack
// Description: N/A
// ----------------------------------------------------------------
template <typename T, bool TMemCopy>
int FArray<T, TMemCopy>::PushBack(const T& Element)
{
	InternalExpand(1);
	Construct(m_pData, m_Num - 1, Element);
	return m_Num - 1;
}

// ----------------------------------------------------------------
// Function:	Append
// Description: N/A
// ----------------------------------------------------------------
template <typename T, bool TMemCopy>
void FArray<T, TMemCopy>::Append(const T* pElements, int Length)
{
	InternalExpand(Length);

	ConstructRange(m_pData, m_Num - Length, m_Num, pElements);
}

// ----------------------------------------------------------------
// Function:	Append
// Description: N/A
// ----------------------------------------------------------------
template <typename T, bool TMemCopy>
void FArray<T, TMemCopy>::Append(const FArray<T, TMemCopy>& v)
{
	Append(v.GetPtr(), v.GetNum());
}

// ----------------------------------------------------------------
// Function:	RemoveAt
// Description: N/A
// ----------------------------------------------------------------
template <typename T, bool TMemCopy>
void FArray<T, TMemCopy>::RemoveAt(int32 iIndex)
{
	F_ASSERT(IsValidIndex(iIndex));

	for (int i = iIndex; i < m_Num - 1; i++)
		Copy(m_pData[i], m_pData[i+1]);

	Destruct(m_pData, m_Num-1);
	InternalShrink(1);
}

// ----------------------------------------------------------------
// Function:	RemoveAtSwap
// Description: O(1) erase. Does not preserve order!
// ----------------------------------------------------------------
template <typename T, bool TMemCopy>
void FArray<T, TMemCopy>::RemoveAtSwap(int32 iIndex)
{
	F_ASSERT(IsValidIndex(iIndex));
	Destruct(m_pData, iIndex);

	if (iIndex != m_Num - 1)
	{
		Construct(m_pData, iIndex, m_pData[m_Num-1]);
		Destruct(m_pData, m_Num - 1);
	}

	InternalShrink(1);
}

// ----------------------------------------------------------------
// Function:	Remove
// Description: N/A
// ----------------------------------------------------------------
template <typename T, bool TMemCopy>
bool FArray<T, TMemCopy>::Remove(const T& Elem)
{
	for (int i = 0; i < m_Num; i++)
		if (m_pData[i] == Elem)
		{
			RemoveAt(i);
			return true;
		}

	return false;
}

// ----------------------------------------------------------------
// Function:	RemoveSwap
// Description: N/A
// ----------------------------------------------------------------
template <typename T, bool TMemCopy>
bool FArray<T, TMemCopy>::RemoveSwap(const T& Elem)
{
	for (int i = 0; i < m_Num; i++)
		if (m_pData[i] == Elem)
		{
			RemoveAtSwap(i);
			return true;
		}

	return false;
}

// ----------------------------------------------------------------
// Function:	PopBack
// Description: N/A
// ----------------------------------------------------------------
template <typename T, bool TMemCopy>
T FArray<T, TMemCopy>::PopBack()
{
	F_ASSERT(m_Num > 0);
	const T Last = m_pData[m_Num-1];
	Destruct(m_pData, m_Num-1);
	InternalShrink(1);
	return Last;
}

// ----------------------------------------------------------------
// Function:	Clear
// Description: N/A
// ----------------------------------------------------------------
template <typename T, bool TMemCopy>
void FArray<T, TMemCopy>::Clear()
{
	DestructRange(m_pData, 0, m_Num);
	m_Num = 0;
}

// ----------------------------------------------------------------
// Function:	ClearAndDeallocate
// Description: N/A
// ----------------------------------------------------------------
template <typename T, bool TMemCopy>
void FArray<T, TMemCopy>::ClearAndDeallocate()
{
	Clear();

	if (m_bUserAllocated)
	{
		m_pData = nullptr;
		m_bUserAllocated = false;
		m_bUserAllowHeapGrow = false;
	}
	else
	{
		delete [] (int8*)m_pData;
		m_Capacity = 0;
		m_pData = nullptr;
	}
}

// ----------------------------------------------------------------
// Function:	SetMemoryZero
// Description: N/A
// ----------------------------------------------------------------
template <typename T, bool TMemCopy>
void FArray<T, TMemCopy>::SetMemoryZero()
{
	if (TMemCopy)
		FMemory::Zero(GetPtr(), GetByteSize());
	else
		F_BREAKPOINT; // Cannot zero non-POD array
}

// ----------------------------------------------------------------
// Function:	OptimizeCapacity
// Description: N/A
// ----------------------------------------------------------------
template <typename T, bool TMemCopy>
void FArray<T, TMemCopy>::OptimizeCapacity()
{
	if (m_Num > 0)
		InternalAllocate(m_Num, true);
	else
		ClearAndDeallocate();
}

// ----------------------------------------------------------------
// Function:	SetNum
// Description: N/A
// ----------------------------------------------------------------
template <typename T, bool TMemCopy>
void FArray<T, TMemCopy>::SetNum(int Num, T DefaultValue)
{
	F_ASSERT(Num >= 0);

	if (Num > m_Num)
	{
		InternalAllocate(Num);
		ConstructRange(m_pData, m_Num, Num, DefaultValue);
		m_Num = Num;
	}
	else if (Num < m_Num)
		Shrink(m_Num - Num);
}

// ----------------------------------------------------------------
// Function:	Expand
// Description: N/A
// ----------------------------------------------------------------
template <typename T, bool TMemCopy>
void FArray<T, TMemCopy>::Expand(int n)
{
	F_ASSERT(n > 0);
	InternalExpand(n);
	ConstructRange(m_pData, m_Num - n, m_Num, T());
}

// ----------------------------------------------------------------
// Function:	Shrink
// Description: N/A
// ----------------------------------------------------------------
template <typename T, bool TMemCopy>
void FArray<T, TMemCopy>::Shrink(int n)
{
	F_ASSERT(n > 0);
	DestructRange(m_pData, m_Num - n, m_Num);
	InternalShrink(n);
}

// ----------------------------------------------------------------
// Function:	Reserve
// Description: N/A
// ----------------------------------------------------------------
template <typename T, bool TMemCopy>
void FArray<T, TMemCopy>::Reserve(int Capacity)
{
	InternalAllocate(Capacity);
}

// ----------------------------------------------------------------
// Function:	GetFirst
// Description: N/A
// ----------------------------------------------------------------
template <typename T, bool TMemCopy>
T& FArray<T, TMemCopy>::GetFirst()
{
	F_ASSERT(m_Num > 0);
	return m_pData[0];
}

// ----------------------------------------------------------------
// Function:	GetFirst
// Description: N/A
// ----------------------------------------------------------------
template <typename T, bool TMemCopy>
const T& FArray<T, TMemCopy>::GetFirst() const
{
	F_ASSERT(m_Num > 0);
	return m_pData[0];
}

// ----------------------------------------------------------------
// Function:	GetLast
// Description: N/A
// ----------------------------------------------------------------
template <typename T, bool TMemCopy>
T& FArray<T, TMemCopy>::GetLast()
{
	F_ASSERT(m_Num > 0);
	return m_pData[m_Num - 1];
}

// ----------------------------------------------------------------
// Function:	GetLast
// Description: N/A
// ----------------------------------------------------------------
template <typename T, bool TMemCopy>
const T& FArray<T, TMemCopy>::GetLast() const
{
	F_ASSERT(m_Num > 0);
	return m_pData[m_Num - 1];
}

// ----------------------------------------------------------------
// Function:	Find
// Description: N/A
// ----------------------------------------------------------------
template <typename T, bool TMemCopy>
int FArray<T, TMemCopy>::Find(const T& v) const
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
template <typename T, bool TMemCopy>
void FArray<T, TMemCopy>::Swap(int i0, int i1)
{
	F_ASSERT(IsValidIndex(i0) && IsValidIndex(i1));

	if (i0 != i1)
	{
		T Temp;
		Copy(Temp, m_pData[i0]);
		Copy(m_pData[i0], m_pData[i1]);
		Copy(m_pData[i1], Temp);
	}
}

// ----------------------------------------------------------------
// Function:	Sort
// Description: N/A
// ----------------------------------------------------------------
template <typename T, bool TMemCopy>
void FArray<T, TMemCopy>::Sort(bool (*pfnLessThan)(const T&, const T&, void*), void* pContext)
{
	QuickSort(0, m_Num-1, pfnLessThan, pContext);
}

// ----------------------------------------------------------------
// Function:	QuickSort
// Description: Not optimized
// ----------------------------------------------------------------
template <typename T, bool TMemCopy>
void FArray<T, TMemCopy>::QuickSort(int i0, int i1, bool (*pfnLessThan)(const T&, const T&, void*), void* pContext)
{
	while (i1 > i0)
	{
		// Pick pivot element
		int iMid = (i0+i1) >> 1;
		int iPivot;
		const T& Low = m_pData[i0];
		const T& Mid = m_pData[iMid];
		const T& High = m_pData[i1];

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
		int iSplit = i0;
		T Pivot;

		Copy(Pivot, m_pData[iPivot]);
		Swap(iPivot, i1);

		for (int i = i0; i < i1; i++)
		{
			if (pfnLessThan(m_pData[i], Pivot, pContext))
				Swap(i, iSplit++);
		}

		Swap(iSplit, i1);

		// Sort
		QuickSort(i0, iSplit-1, pfnLessThan, pContext);
		//QuickSort(iSplit+1, i1);
		i0 = iSplit+1;
	}
}

// ----------------------------------------------------------------
// Function:	BinarySearch
// Description: N/A
// ----------------------------------------------------------------
template <typename T, bool TMemCopy>
bool FArray<T, TMemCopy>::BinarySearch(const T& Value, int* piIndex) const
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
// Function:	operator []
// Description: N/A
// ----------------------------------------------------------------
template <typename T, bool TMemCopy>
T& FArray<T, TMemCopy>::operator [] (int i)
{
	F_ASSERT(IsValidIndex(i));
	return m_pData[i];
}

// ----------------------------------------------------------------
// Function:	operator []
// Description: N/A
// ----------------------------------------------------------------
template <typename T, bool TMemCopy>
const T& FArray<T, TMemCopy>::operator [] (int i) const
{
	F_ASSERT(IsValidIndex(i));
	return m_pData[i];
}

// ----------------------------------------------------------------
// Function:	operator =
// Description: N/A
// ----------------------------------------------------------------
template <typename T, bool TMemCopy>
void FArray<T, TMemCopy>::operator = (const FArray<T, TMemCopy>& v)
{
	if (this != &v)
	{
		Clear();
		InternalAllocate(v.m_Num);

		m_Num = v.m_Num;
		ConstructRange(m_pData, 0, m_Num, v.m_pData);
	}
}

// ----------------------------------------------------------------
// Function:	operator ==
// Description: N/A
// ----------------------------------------------------------------
template <typename T, bool TMemCopy>
bool FArray<T, TMemCopy>::operator == (const FArray<T, TMemCopy>& v) const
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
// Function:	InternalExpand
// Description: N/A
// ----------------------------------------------------------------
template <typename T, bool TMemCopy>
void FArray<T, TMemCopy>::InternalExpand(int n)
{
	F_ASSERT(n >= 0);

	int NewLength = m_Num + n;
	if (NewLength > m_Capacity)
	{
		int NewCapacity = GetCapacityFromLength(NewLength);
		InternalAllocate(NewCapacity);
	}

	m_Num = NewLength;
}

// ----------------------------------------------------------------
// Function:	InternalShrink
// Description: N/A
// ----------------------------------------------------------------
template <typename T, bool TMemCopy>
void FArray<T, TMemCopy>::InternalShrink(int n)
{
	F_ASSERT(n >= 0);

	m_Num -= n;

	if (m_Num <= 0)
		m_Num = 0;
}

// ----------------------------------------------------------------
// Function:	InternalAllocate
// Description: N/A
// ----------------------------------------------------------------
template <typename T, bool TMemCopy>
void FArray<T, TMemCopy>::InternalAllocate(int Capacity, bool bAllocShrink)
{
	if (Capacity <= m_Capacity)
	{
		if (m_bUserAllocated || !bAllocShrink || Capacity == m_Capacity)
			return;
	}
	else if (m_bUserAllocated && !m_bUserAllowHeapGrow)
	{
		F_BREAKPOINT; // out of memory
	}

	m_Capacity = Capacity;

	if (m_pData)
	{
		T* pData = (T*)new int8 [sizeof(T) * m_Capacity];

		for (int i = 0; i < m_Num; i++)
			Construct(pData, i, m_pData[i]);

		DestructRange(m_pData, 0, m_Num);

		if (m_bUserAllocated)
			m_bUserAllocated = false;
		else
			delete [] (int8*)m_pData;

		m_pData = pData;
	}
	else
		m_pData = (T*)new int8 [sizeof(T) * m_Capacity];
}

// ----------------------------------------------------------------
// Function:	GetCapacityFromLength
// Description: N/A
// ----------------------------------------------------------------
template <typename T, bool TMemCopy>
int FArray<T, TMemCopy>::GetCapacityFromLength(int n)
{
	const int MinLength = 1 << 3;
	return FMax(MinLength, FMath::RoundNextPow2(n));
}

// ----------------------------------------------------------------
// Function:	Construct
// Description: N/A
// ----------------------------------------------------------------
template <typename T, bool TMemCopy>
void FArray<T, TMemCopy>::Construct(T* pPtr, int iIndex, const T& Value)
{
	if (TMemCopy)
	{
		pPtr[iIndex] = Value;
	}
	else
	{
		FPlacementNew(pPtr+iIndex, Value);
	}
}

// ----------------------------------------------------------------
// Function:	Construct
// Description: N/A
// ----------------------------------------------------------------
template <typename T, bool TMemCopy>
void FArray<T, TMemCopy>::ConstructRange(T* pPtr, int iStart, int iEnd, const T& Value)
{
	if (TMemCopy)
	{
		pPtr += iStart;
		for (int i = iEnd - iStart; i--;)
			*pPtr++ = Value;
	}
	else
	{
		for (int i = iStart; i < iEnd; i++)
			Construct(pPtr, i, Value);
	}
}

// ----------------------------------------------------------------
// Function:	Construct
// Description: N/A
// ----------------------------------------------------------------
template <typename T, bool TMemCopy>
void FArray<T, TMemCopy>::ConstructRange(T* pPtr, int iStart, int iEnd, const T* pValues)
{
	if (TMemCopy)
	{
		FMemory::Copy(pPtr + iStart, pValues, sizeof(T)*(iEnd - iStart));
	}
	else
	{
		for (int i = iStart; i < iEnd; i++)
			Construct(pPtr, i, pValues[i-iStart]);
	}
}

// ----------------------------------------------------------------
// Function:	Destruct
// Description: N/A
// ----------------------------------------------------------------
template <typename T, bool TMemCopy>
void FArray<T, TMemCopy>::Destruct(T* pPtr, int iIndex)
{
	if (!TMemCopy)
		pPtr[iIndex].~T();
}

// ----------------------------------------------------------------
// Function:	Destruct
// Description: N/A
// ----------------------------------------------------------------
template <typename T, bool TMemCopy>
void FArray<T, TMemCopy>::DestructRange(T* pPtr, int iStart, int iEnd)
{
	if (!TMemCopy)
	{
		for (int i = iStart; i < iEnd; i++)
			Destruct(pPtr, i);
	}
}

// ----------------------------------------------------------------
// Function:	Copy
// Description: N/A
// ----------------------------------------------------------------
template <typename T, bool TMemCopy>
void FArray<T, TMemCopy>::Copy(T& rDst, const T& rSrc)
{
	//if (TMemCopy)
	//	FMemCopy(&rDst, &rSrc, sizeof(T));
	//else
		rDst = rSrc;
}

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

// ----------------------------------------------------------------
// Class:		FArrayInplace
// Description: Array using inplace memory (stack)
// ----------------------------------------------------------------
template <typename T, int TCapacity, bool THeapGrow, bool TMemCopy = false>
class FArrayInplace : public FArray<T, TMemCopy>
{
public:
	FArrayInplace() : FArray<T, TMemCopy>(m_StaticData, sizeof(m_StaticData), THeapGrow) { }
	FArrayInplace(int Num, T DefaultValue = T()) : FArray<T, TMemCopy>(m_StaticData, sizeof(m_StaticData), THeapGrow) { SetNum(Num, DefaultValue); }
	FArrayInplace(const FArrayInplace<T, TCapacity, THeapGrow, TMemCopy>& Other) : FArray<T, TMemCopy>(m_StaticData, sizeof(m_StaticData), THeapGrow) { *this = Other; }
	FArrayInplace(FArrayInplace<T, TCapacity, THeapGrow, TMemCopy>&&);
	~FArrayInplace() { FArray<T, TMemCopy>::ClearAndDeallocate(); }

	void operator = (const FArrayInplace<T, TCapacity, THeapGrow, TMemCopy>& v) { FArray<T, TMemCopy>::operator = (v); }

private:
	uint8 m_StaticData[TCapacity * sizeof(T)];
};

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
		FArray<T, TMemCopy>::ConstructUserMemory(m_StaticData, sizeof(m_StaticData), THeapGrow);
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
template <typename T> using FArrayPOD = FArray<T, true>;
template <typename T, int TCapacity, bool THeapGrow> using FArrayInplacePOD = FArrayInplace<T, TCapacity, THeapGrow, true>;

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
		F_SAFEARRAYDELETE(m_pData);
	}

	void SetNum(int Length)
	{
		F_SAFEARRAYDELETE(m_pData);

		m_Num = Length;
		m_pData = new T [Length];
	}

	F_FORCEINLINE T* GetPtr() { return m_pData; }
	F_FORCEINLINE int GetNum() const { return m_Num; }
	F_FORCEINLINE const T* GetPtr() const { return m_pData; }
	F_FORCEINLINE T& operator [] (int i) { F_ASSERT(IsValidIndex(i)); return m_pData[i]; }
	F_FORCEINLINE const T& operator [] (int i) const { F_ASSERT(IsValidIndex(i)); return m_pData[i]; }
	F_FORCEINLINE bool IsValidIndex(int iIndex) const { return iIndex >= 0 && iIndex < m_Num; }

private:
	FFixedArray(const FFixedArray<T>& v) { }
	void operator = (const FFixedArray<T>&) { }

	T* m_pData;
	int32 m_Num;
};
