// ----------------------------------------------------------------
// File: array.h
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#pragma once

#include <framework/base/libc.h>
#include <framework/base/math/math.h>

// ----------------------------------------------------------------
// Class:		FArray
// Description: Generic array class
// ----------------------------------------------------------------
template <typename T, bool TMEMCOPY = false>
class FArray
{
public:
	// Constructs a zero length array
	FArray();
	// Constructs a copy of another array
	FArray(const FArray<T, TMEMCOPY>& v);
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
	void Append(const FArray<T, TMEMCOPY>& v);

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

	// Tries to reduce the capacity to avoid wasting storage
	void OptimizeCapacity();
	// Find the specified element using linear search. Returns -1 if not found
	int Find(const T& v) const;
	// Sort array
	void Sort(bool (*pfnCompare)(const T&, const T&, void*), void* pContext = nullptr);
	// Swap two values in the array
	void Swap(int i0, int i1);
	// Binary search requires that all elements are sorted!
	bool BinarySearch(const T& Value, int* piIndex) const;

	// Set array length
	void SetLength(int Length);
	// Increment length by one and return a reference to the new element
	T& Increment();
	// Increment the length of the array
	void Expand(int n);
	// Decrement the length of the array
	void Shrink(int n);
	// Ensures no reallocation occurs for any size less than the specified
	void Reserve(int Capacity);

	// Copies the content of another array structure
	void operator = (const FArray<T, TMEMCOPY>&);
	// Compares this array with the other array
	bool operator == (const FArray<T, TMEMCOPY>&);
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
	F_FORCEINLINE int GetLength() const { return m_Length; }
	// Returns the byte length
	F_FORCEINLINE int GetByteLength() const { return m_Length * sizeof(T); }
	// Returns the number of elements this array currently can hold
	F_FORCEINLINE int GetCapacity() const { return m_Capacity; }
	// Returns true if this array is empty
	F_FORCEINLINE bool IsEmpty() const { return m_Length == 0; }
	// Returns true if this array is non-empty
	F_FORCEINLINE bool IsNonEmpty() const { return m_Length > 0; }
	// Returns true if the specified index is a valid index
	F_FORCEINLINE bool IsValidIndex(int iIndex) const { return iIndex >= 0 && iIndex < m_Length; }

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

private:
	// Pointer to first element
	T* m_pData;
	// Current number of elements
	uint32	m_Length;
	// Maximum number of elements m_pData can hold
	uint32	m_Capacity : 30;
	// Indicates that m_pData is user allocated
	uint32	m_bUserAllocated : 1;
	// If user allocated, array may grow beyond user memory by switching to heap memory
	uint32	m_bUserAllowHeapGrow : 1;
};

// ----------------------------------------------------------------
// Function:	FArray
// Description: N/A
// ----------------------------------------------------------------
template <typename T, bool TMEMCOPY>
FArray<T, TMEMCOPY>::FArray()
{
	m_Length = 0;
	m_Capacity = 0;
	m_pData = nullptr;
	m_bUserAllocated = false;
	m_bUserAllowHeapGrow = false;
}

// ----------------------------------------------------------------
// Function:	FArray
// Description: N/A
// ----------------------------------------------------------------
template <typename T, bool TMEMCOPY>
FArray<T, TMEMCOPY>::FArray(const FArray<T, TMEMCOPY>& v)
{
	m_Length = v.m_Length;
	m_Capacity = v.m_Length;
	m_bUserAllocated = false;
	m_bUserAllowHeapGrow = false;

	if (m_Capacity > 0)
	{
		m_pData	= (T*)FNew int8 [sizeof(T) * m_Capacity];
		ConstructRange(m_pData, 0, m_Length, v.m_pData);
	}
	else
		m_pData = nullptr;
}

// ----------------------------------------------------------------
// Function:	FArray
// Description: N/A
// ----------------------------------------------------------------
template <typename T, bool TMEMCOPY>
FArray<T, TMEMCOPY>::FArray(void* pMem, int nBytes, bool bAllowHeapGrow)
{
	m_Length = 0;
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
template <typename T, bool TMEMCOPY>
FArray<T, TMEMCOPY>::~FArray()
{
	ClearAndDeallocate();
}

// ----------------------------------------------------------------
// Function:	ConstructUserMemory
// Description: N/A
// ----------------------------------------------------------------
template <typename T, bool TMEMCOPY>
void FArray<T, TMEMCOPY>::ConstructUserMemory(void* pMem, int nBytes, bool bAllowHeapGrow)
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
template <typename T, bool TMEMCOPY>
void FArray<T, TMEMCOPY>::InsertAt(int iIndex, const T& Element)
{
	InternalExpand(1);
	F_ASSERT(IsValidIndex(iIndex));

	if (m_Length > 1)
	{
		Construct(m_pData, m_Length-1, m_pData[m_Length-2]);

		for (int i = m_Length - 3; i >= iIndex; i--)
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
template <typename T, bool TMEMCOPY>
int FArray<T, TMEMCOPY>::PushBack(const T& Element)
{
	InternalExpand(1);
	Construct(m_pData, m_Length - 1, Element);
	return m_Length - 1;
}

// ----------------------------------------------------------------
// Function:	Append
// Description: N/A
// ----------------------------------------------------------------
template <typename T, bool TMEMCOPY>
void FArray<T, TMEMCOPY>::Append(const T* pElements, int Length)
{
	InternalExpand(Length);

	ConstructRange(m_pData, m_Length - Length, m_Length, pElements);
}

// ----------------------------------------------------------------
// Function:	Append
// Description: N/A
// ----------------------------------------------------------------
template <typename T, bool TMEMCOPY>
void FArray<T, TMEMCOPY>::Append(const FArray<T, TMEMCOPY>& v)
{
	Append(v.GetPtr(), v.GetLength());
}

// ----------------------------------------------------------------
// Function:	RemoveAt
// Description: N/A
// ----------------------------------------------------------------
template <typename T, bool TMEMCOPY>
void FArray<T, TMEMCOPY>::RemoveAt(int32 iIndex)
{
	F_ASSERT(IsValidIndex(iIndex));

	for (int i = iIndex; i < m_Length - 1; i++)
		Copy(m_pData[i], m_pData[i+1]);

	Destruct(m_pData, m_Length-1);
	InternalShrink(1);
}

// ----------------------------------------------------------------
// Function:	RemoveAtSwap
// Description: O(1) erase. Does not preserve order!
// ----------------------------------------------------------------
template <typename T, bool TMEMCOPY>
void FArray<T, TMEMCOPY>::RemoveAtSwap(int32 iIndex)
{
	F_ASSERT(IsValidIndex(iIndex));
	Destruct(m_pData, iIndex);

	if (iIndex != m_Length-1)
	{
		Construct(m_pData, iIndex, m_pData[m_Length-1]);
		Destruct(m_pData, m_Length-1);
	}

	InternalShrink(1);
}

// ----------------------------------------------------------------
// Function:	Remove
// Description: N/A
// ----------------------------------------------------------------
template <typename T, bool TMEMCOPY>
bool FArray<T, TMEMCOPY>::Remove(const T& Elem)
{
	for (int i = 0; i < m_Length; i++)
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
template <typename T, bool TMEMCOPY>
bool FArray<T, TMEMCOPY>::RemoveSwap(const T& Elem)
{
	for (int i = 0; i < m_Length; i++)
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
template <typename T, bool TMEMCOPY>
T FArray<T, TMEMCOPY>::PopBack()
{
	F_ASSERT(m_Length > 0);
	T Last = m_pData[m_Length-1];
	Destruct(m_pData, m_Length-1);
	InternalShrink(1);
	return Last;
}

// ----------------------------------------------------------------
// Function:	Clear
// Description: N/A
// ----------------------------------------------------------------
template <typename T, bool TMEMCOPY>
void FArray<T, TMEMCOPY>::Clear()
{
	DestructRange(m_pData, 0, m_Length);
	m_Length = 0;
}

// ----------------------------------------------------------------
// Function:	ClearAndDeallocate
// Description: N/A
// ----------------------------------------------------------------
template <typename T, bool TMEMCOPY>
void FArray<T, TMEMCOPY>::ClearAndDeallocate()
{
	Clear();

	if (!m_bUserAllocated)
	{
		delete [] (int8*)m_pData;
		m_Capacity = 0;
		m_pData = nullptr;
	}
}

// ----------------------------------------------------------------
// Function:	OptimizeCapacity
// Description: N/A
// ----------------------------------------------------------------
template <typename T, bool TMEMCOPY>
void FArray<T, TMEMCOPY>::OptimizeCapacity()
{
	if (m_Length > 0)
		InternalAllocate(m_Length, true);
	else
		ClearAndDeallocate();
}

// ----------------------------------------------------------------
// Function:	SetLength
// Description: N/A
// ----------------------------------------------------------------
template <typename T, bool TMEMCOPY>
void FArray<T, TMEMCOPY>::SetLength(int Length)
{
	F_ASSERT(Length >= 0);

	if (Length > m_Length)
	{
		InternalAllocate(Length);
		ConstructRange(m_pData, m_Length, Length, T());
		m_Length = Length;
	}
	else if (Length < m_Length)
		Shrink(m_Length - Length);
}

// ----------------------------------------------------------------
// Function:	Expand
// Description: N/A
// ----------------------------------------------------------------
template <typename T, bool TMEMCOPY>
void FArray<T, TMEMCOPY>::Expand(int n)
{
	F_ASSERT(n > 0);
	InternalExpand(n);
	ConstructRange(m_pData, m_Length - n, m_Length, T());
}

// ----------------------------------------------------------------
// Function:	Increment
// Description: N/A
// ----------------------------------------------------------------
template <typename T, bool TMEMCOPY>
T& FArray<T, TMEMCOPY>::Increment()
{
	Expand(1);
	return GetLast();
}

// ----------------------------------------------------------------
// Function:	Shrink
// Description: N/A
// ----------------------------------------------------------------
template <typename T, bool TMEMCOPY>
void FArray<T, TMEMCOPY>::Shrink(int n)
{
	F_ASSERT(n > 0);
	DestructRange(m_pData, m_Length - n, m_Length);
	InternalShrink(n);
}

// ----------------------------------------------------------------
// Function:	Reserve
// Description: N/A
// ----------------------------------------------------------------
template <typename T, bool TMEMCOPY>
void FArray<T, TMEMCOPY>::Reserve(int Capacity)
{
	InternalAllocate(Capacity);
}

// ----------------------------------------------------------------
// Function:	GetFirst
// Description: N/A
// ----------------------------------------------------------------
template <typename T, bool TMEMCOPY>
T& FArray<T, TMEMCOPY>::GetFirst()
{
	F_ASSERT(m_Length > 0);
	return m_pData[0];
}

// ----------------------------------------------------------------
// Function:	GetFirst
// Description: N/A
// ----------------------------------------------------------------
template <typename T, bool TMEMCOPY>
const T& FArray<T, TMEMCOPY>::GetFirst() const
{
	F_ASSERT(m_Length > 0);
	return m_pData[0];
}

// ----------------------------------------------------------------
// Function:	GetLast
// Description: N/A
// ----------------------------------------------------------------
template <typename T, bool TMEMCOPY>
T& FArray<T, TMEMCOPY>::GetLast()
{
	F_ASSERT(m_Length > 0);
	return m_pData[m_Length - 1];
}

// ----------------------------------------------------------------
// Function:	GetLast
// Description: N/A
// ----------------------------------------------------------------
template <typename T, bool TMEMCOPY>
const T& FArray<T, TMEMCOPY>::GetLast() const
{
	F_ASSERT(m_Length > 0);
	return m_pData[m_Length - 1];
}

// ----------------------------------------------------------------
// Function:	Find
// Description: N/A
// ----------------------------------------------------------------
template <typename T, bool TMEMCOPY>
int FArray<T, TMEMCOPY>::Find(const T& v) const
{
	for (int i = 0; i < GetLength(); i++)
		if (m_pData[i] == v)
			return i;

	return -1;
}

// ----------------------------------------------------------------
// Function:	Swap
// Description: N/A
// ----------------------------------------------------------------
template <typename T, bool TMEMCOPY>
void FArray<T, TMEMCOPY>::Swap(int i0, int i1)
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
template <typename T, bool TMEMCOPY>
void FArray<T, TMEMCOPY>::Sort(bool (*pfnLessThan)(const T&, const T&, void*), void* pContext)
{
	QuickSort(0, m_Length-1, pfnLessThan, pContext);
}

// ----------------------------------------------------------------
// Function:	QuickSort
// Description: Not optimized
// ----------------------------------------------------------------
template <typename T, bool TMEMCOPY>
void FArray<T, TMEMCOPY>::QuickSort(int i0, int i1, bool (*pfnLessThan)(const T&, const T&, void*), void* pContext)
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
template <typename T, bool TMEMCOPY>
bool FArray<T, TMEMCOPY>::BinarySearch(const T& Value, int* piIndex) const
{
	const int nLength = GetLength();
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
template <typename T, bool TMEMCOPY>
T& FArray<T, TMEMCOPY>::operator [] (int i)
{
	F_ASSERT(IsValidIndex(i));
	return m_pData[i];
}

// ----------------------------------------------------------------
// Function:	operator []
// Description: N/A
// ----------------------------------------------------------------
template <typename T, bool TMEMCOPY>
const T& FArray<T, TMEMCOPY>::operator [] (int i) const
{
	F_ASSERT(IsValidIndex(i));
	return m_pData[i];
}

// ----------------------------------------------------------------
// Function:	operator =
// Description: N/A
// ----------------------------------------------------------------
template <typename T, bool TMEMCOPY>
void FArray<T, TMEMCOPY>::operator = (const FArray<T, TMEMCOPY>& v)
{
	Clear();
	InternalAllocate(v.m_Length);

	m_Length = v.m_Length;
	ConstructRange(m_pData, 0, m_Length, v.m_pData);
}

// ----------------------------------------------------------------
// Function:	operator ==
// Description: N/A
// ----------------------------------------------------------------
template <typename T, bool TMEMCOPY>
bool FArray<T, TMEMCOPY>::operator == (const FArray<T, TMEMCOPY>& v)
{
	if (m_Length != v.m_Length)
		return false;

	for (int i = 0; i < m_Length; i++)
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
template <typename T, bool TMEMCOPY>
void FArray<T, TMEMCOPY>::InternalExpand(int n)
{
	F_ASSERT(n >= 0);

	int NewLength = m_Length + n;
	if (NewLength > m_Capacity)
	{
		int NewCapacity = GetCapacityFromLength(NewLength);
		InternalAllocate(NewCapacity);
	}

	m_Length = NewLength;
}

// ----------------------------------------------------------------
// Function:	InternalShrink
// Description: N/A
// ----------------------------------------------------------------
template <typename T, bool TMEMCOPY>
void FArray<T, TMEMCOPY>::InternalShrink(int n)
{
	F_ASSERT(n >= 0);

	m_Length -= n;

	if (m_Length <= 0)
		m_Length = 0;
}

// ----------------------------------------------------------------
// Function:	InternalAllocate
// Description: N/A
// ----------------------------------------------------------------
template <typename T, bool TMEMCOPY>
void FArray<T, TMEMCOPY>::InternalAllocate(int Capacity, bool bAllocShrink)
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
		T* pData = (T*)FNew int8 [sizeof(T) * m_Capacity];

		for (int i = 0; i < m_Length; i++)
			Construct(pData, i, m_pData[i]);

		DestructRange(m_pData, 0, m_Length);

		if (m_bUserAllocated)
			m_bUserAllocated = false;
		else
			delete [] (int8*)m_pData;

		m_pData = pData;
	}
	else
		m_pData = (T*)FNew int8 [sizeof(T) * m_Capacity];
}

// ----------------------------------------------------------------
// Function:	GetCapacityFromLength
// Description: N/A
// ----------------------------------------------------------------
template <typename T, bool TMEMCOPY>
int FArray<T, TMEMCOPY>::GetCapacityFromLength(int n)
{
	const int MinLength = 1 << 3;
	return FMax(MinLength, FMath::RoundNextPow2(n));
}

// ----------------------------------------------------------------
// Function:	Construct
// Description: N/A
// ----------------------------------------------------------------
template <typename T, bool TMEMCOPY>
void FArray<T, TMEMCOPY>::Construct(T* pPtr, int iIndex, const T& Value)
{
	if (TMEMCOPY)
	{
		pPtr[iIndex] = Value;
	}
	else
	{
		FPlacementNew (pPtr+iIndex) T(Value);
	}
}

// ----------------------------------------------------------------
// Function:	Construct
// Description: N/A
// ----------------------------------------------------------------
template <typename T, bool TMEMCOPY>
void FArray<T, TMEMCOPY>::ConstructRange(T* pPtr, int iStart, int iEnd, const T& Value)
{
	if (TMEMCOPY)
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
template <typename T, bool TMEMCOPY>
void FArray<T, TMEMCOPY>::ConstructRange(T* pPtr, int iStart, int iEnd, const T* pValues)
{
	if (TMEMCOPY)
	{
		FMemCopy(pPtr+iStart, pValues, sizeof(T)*(iEnd-iStart));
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
template <typename T, bool TMEMCOPY>
void FArray<T, TMEMCOPY>::Destruct(T* pPtr, int iIndex)
{
	if (!TMEMCOPY)
		pPtr[iIndex].~T();
}

// ----------------------------------------------------------------
// Function:	Destruct
// Description: N/A
// ----------------------------------------------------------------
template <typename T, bool TMEMCOPY>
void FArray<T, TMEMCOPY>::DestructRange(T* pPtr, int iStart, int iEnd)
{
	if (!TMEMCOPY)
	{
		for (int i = iStart; i < iEnd; i++)
			Destruct(pPtr, i);
	}
}

// ----------------------------------------------------------------
// Function:	Copy
// Description: N/A
// ----------------------------------------------------------------
template <typename T, bool TMEMCOPY>
void FArray<T, TMEMCOPY>::Copy(T& rDst, const T& rSrc)
{
	//if (TMEMCOPY)
	//	FMemCopy(&rDst, &rSrc, sizeof(T));
	//else
		rDst = rSrc;
}

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

// ----------------------------------------------------------------
// Class:		FArrayPOD
// Description: POD specialization
// ----------------------------------------------------------------
template <typename T>
class FArrayPOD : public FArray<T, true>
{
public:
	FArrayPOD() { }
	FArrayPOD(const FArrayPOD<T>& v) : FArray<T, true>(v) { }
	~FArrayPOD() { FArray<T, true>::ClearAndDeallocate(); }

	void operator = (const FArrayPOD<T>& v) { FArray<T, true>::operator = (v); }
};

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

// ----------------------------------------------------------------
// Class:		FArrayInplace
// Description: Array using inplace memory (stack)
// ----------------------------------------------------------------
template <typename T, int TCAPACITY, bool THEAPGROW, bool TMEMCOPY = false>
class FArrayInplace : public FArray<T, TMEMCOPY>
{
public:
	FArrayInplace() : FArray<T, TMEMCOPY>(m_StaticData, sizeof(m_StaticData), THEAPGROW) { }
	FArrayInplace(const FArrayInplace<T, TCAPACITY, THEAPGROW, TMEMCOPY>& v) : FArray<T, TMEMCOPY>(m_StaticData, sizeof(m_StaticData), THEAPGROW) { *this = v; }
	~FArrayInplace() { FArray<T, TMEMCOPY>::ClearAndDeallocate(); }

	void operator = (const FArrayInplace<T, TCAPACITY, THEAPGROW, TMEMCOPY>& v) { FArray<T, TMEMCOPY>::operator = (v); }

private:
	uint8 m_StaticData[TCAPACITY * sizeof(T)];
};

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

// ----------------------------------------------------------------
// Class:		FArrayInplacePOD
// Description: POD specialization
// ----------------------------------------------------------------
template <typename T, int TCAPACITY, bool THEAPGROW>
class FArrayInplacePOD : public FArrayInplace<T, TCAPACITY, THEAPGROW, true>
{
public:
	FArrayInplacePOD() : FArrayInplace<T, TCAPACITY, THEAPGROW, true>() { }
	FArrayInplacePOD(const FArrayInplacePOD<T, TCAPACITY, THEAPGROW>& v) : FArrayInplace<T, TCAPACITY, THEAPGROW, true>(v) { }
	~FArrayInplacePOD() { FArrayInplace<T, TCAPACITY, THEAPGROW, true>::ClearAndDeallocate(); }

	void operator = (const FArrayInplacePOD<T, TCAPACITY, THEAPGROW>& v) { FArrayInplace<T, TCAPACITY, THEAPGROW, true>::operator = (v); }
};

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
		m_Length = 0;
		m_pData = nullptr;
	}

	FFixedArray(int Length)
	{
		m_Length = 0;
		m_pData = nullptr;

		SetLength(Length);
	}

	~FFixedArray()
	{
		F_SAFEARRAYDELETE(m_pData);
	}

	void SetLength(int Length)
	{
		F_SAFEARRAYDELETE(m_pData);

		m_Length = Length;
		m_pData = FNew T [Length];
	}

	F_FORCEINLINE T* GetPtr()							{ return m_pData; }
	F_FORCEINLINE int GetLength() const					{ return m_Length; }
	F_FORCEINLINE const T* GetPtr() const				{ return m_pData; }
	F_FORCEINLINE T& operator [] (int i)				{ F_ASSERT(IsValidIndex(i)); return m_pData[i]; }
	F_FORCEINLINE const T& operator [] (int i) const	{ F_ASSERT(IsValidIndex(i)); return m_pData[i]; }
	F_FORCEINLINE bool IsValidIndex(int iIndex) const	{ return iIndex >= 0 && iIndex < m_Length; }

private:
	FFixedArray(const FFixedArray<T>& v) { }
	void operator = (const FFixedArray<T>&) { }

	T* m_pData;
	int32 m_Length;
};
