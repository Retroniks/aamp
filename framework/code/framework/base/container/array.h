// ----------------------------------------------------------------
// File: array.h
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#pragma once

#include <concepts>
#include <type_traits>
#include <initializer_list>
#include <framework/base/math/math.h>
#include <framework/base/memory/memory.h>
#include <framework/base/types/validated.h>

// ----------------------------------------------------------------
// Class:		FArray
// Description:	Generic array class
// ----------------------------------------------------------------
template <typename T, uint TMemAlignment = 0>
class FArray
{
public:
	// Constructs an empty array
	FArray();
	// Constructs a copy of another array
	FArray(const FArray<T, TMemAlignment>&);
	// Constructs from rvalue reference
	FArray(FArray<T, TMemAlignment>&&) noexcept;
	// Constructs a copy of another array with element conversion
	template <typename U> requires (!std::same_as<U, T> && std::convertible_to<const U&, T>) explicit FArray(const FArray<U, TMemAlignment>&);
	// Constructs a zero length array from user allocated memory
	FArray(void* pMem, int nBytes, bool bAllowHeapGrow);
	// Constructs from initializer_list
	FArray(const std::initializer_list<T>& InitializerList);
	// Deallocates array memory
	~FArray();

	// Initialize array with user allocated memory
	void SetUserMemory(void* pMem, uint nBytes, bool bAllowHeapGrow);

	// Insert a new value at the specified index
	void InsertAt(int iIndex, const T& Value);
	// Insert a new value at the specified index using move semantics
	void InsertAt(int iIndex, T&& Value);
	// Insert another array the end of this array
	void Append(const T* pValues, uint Length);
	// Insert another array the end of this array
	void Append(const FArray<T, TMemAlignment>& v);
	// Append initializer_list
	void Append(const std::initializer_list<T>& InitializerList);
	// Insert at the end of the array and returns the index to it
	int PushBack(const T& Value);
	// Insert at the end of the array using move semantics and returns the index to it
	int PushBack(T&& Value);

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

	// Clear array but don not deallocate memory
	void Clear();
	// Clear array and deallocate memory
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

	// Find the specified value using linear search. Returns empty optional if not found
	FValidatedIndex Find(const T& v) const;
	// Swap two values in the array
	void Swap(int i0, int i1);
	// Sort array with default < operator
	void Sort();
	// Sort array
	void Sort(bool (*pfnCompare)(const T&, const T&, void*), void* pContext = nullptr);
	// Binary search (requires a sorted array)
	bool BinarySearch(const T& Value, uint* piIndex) const;
	// Returns the first index where Predicate is true using linear search. Returns empty optional if not found
	template <typename TPredicate> requires FConcept::Predicate<TPredicate, const T&> FValidatedIndex Find(TPredicate Predicate) const;
	// Returns the first index where LessThan is false. Returns empty optional if there is none (requires a sorted array)
	template <typename TPredicate> FValidatedIndex LowerBound(TPredicate LessThan) const;

	// Returns a reference to the first value
	constexpr T& GetFirst();
	// Returns a reference to the last value
	constexpr T& GetLast();
	// Returns a reference to the first value
	constexpr const T& GetFirst() const;
	// Returns a reference to the last value
	constexpr const T& GetLast() const;
	// Returns a pointer to the first value of the array
	constexpr const T* GetPtr() const { return m_pData; }
	// Returns a pointer to the first value of the array
	F_INLINE constexpr T* GetPtr() { return m_pData; }
	// Returns the number of values in the array
	F_INLINE constexpr int GetNum() const { return m_Num; }
	// Returns the size in bytes
	F_INLINE constexpr size_t GetByteSize() const { return size_t(m_Num) * sizeof(T); }
	// Returns the number of values this array currently can hold
	F_INLINE constexpr int GetCapacity() const { return m_Capacity; }
	// Returns true if this array is empty
	F_INLINE constexpr bool IsEmpty() const { return m_Num == 0; }
	// Returns true if this array is non-empty
	F_INLINE constexpr bool IsNonEmpty() const { return m_Num > 0; }
	// Returns true if the specified index is a valid index
	F_INLINE constexpr bool IsValidIndex(int iIndex) const { return iIndex >= 0 && iIndex < int(m_Num); }

	// Copies the content of another array structure
	void operator = (const FArray<T, TMemAlignment>&) noexcept;
	// Moves the content from another array structure
	void operator = (FArray<T, TMemAlignment>&&) noexcept;
	// Equality comparison
	constexpr bool operator == (const FArray<T, TMemAlignment>&) const;
	// Inequality comparison
	constexpr bool operator != (const FArray<T, TMemAlignment>& Other) const { return !(*this == Other); }
	// Returns a reference to the i'th value
	constexpr T& operator [] (int i);
	// Returns a const reference to the i'th value
	constexpr const T& operator [] (int i) const;

	// Standard begin/end iterators
	F_INLINE constexpr T* begin() noexcept { return GetPtr(); }
	F_INLINE constexpr T* end() noexcept { return GetPtr() + GetNum(); }
	F_INLINE constexpr const T* begin() const noexcept { return GetPtr(); }
	F_INLINE constexpr const T* end() const noexcept { return GetPtr() + GetNum(); }

private:
	void QuickSort(int i0, int i1, bool (*pfnCompare)(const T&, const T&, void*), void* pContext);

	void InternalExpand(uint n, bool bRoundCapacity);
	void InternalShrink(uint n);
	void InternalAllocate(uint Capacity, bool bAllowShrink = false);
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
// Description:	N/A
// ----------------------------------------------------------------
template <typename T, uint TMemAlignment>
FArray<T, TMemAlignment>::FArray()
{
	m_Num = 0;
	m_Capacity = 0;
	m_pData = nullptr;
	m_bUserAllocated = false;
	m_bUserAllowHeapGrow = false;
}

// ----------------------------------------------------------------
// Function:	FArray
// Description:	N/A
// ----------------------------------------------------------------
template <typename T, uint TMemAlignment>
FArray<T, TMemAlignment>::FArray(const FArray<T, TMemAlignment>& Other) : FArray()
{
	operator = (Other);
}

// ----------------------------------------------------------------
// Function:	FArray
// Description:	N/A
// ----------------------------------------------------------------
template <typename T, uint TMemAlignment>
FArray<T, TMemAlignment>::FArray(FArray<T, TMemAlignment>&& rOther) noexcept : FArray()
{
	operator = (FMove(rOther));
}

// ----------------------------------------------------------------
// Function:	FArray
// Description:	Constructs a copy of another array with element conversion
// ----------------------------------------------------------------
template <typename T, uint TMemAlignment>
template <typename U>
requires (!std::same_as<U, T> && std::convertible_to<const U&, T>)
FArray<T, TMemAlignment>::FArray(const FArray<U, TMemAlignment>& Other) : FArray()
{
	m_Num = Other.GetNum();

	if (m_Num > 0)
	{
		InternalAllocate(m_Num);

		for (uint i = 0; i < m_Num; i++)
			CopyConstruct(m_pData[i], static_cast<T>(Other[i]));
	}
}

// ----------------------------------------------------------------
// Function:	FArray
// Description:	N/A
// ----------------------------------------------------------------
template <typename T, uint TMemAlignment>
FArray<T, TMemAlignment>::FArray(void* pMem, int nBytes, bool bAllowHeapGrow) : FArray()
{
	SetUserMemory(pMem, nBytes, bAllowHeapGrow);
}

// ----------------------------------------------------------------
// Function:	FArray
// Description:	N/A
// ----------------------------------------------------------------
template <typename T, uint TMemAlignment>
FArray<T, TMemAlignment>::FArray(const std::initializer_list<T>& InitializerList) : FArray()
{
	Append(InitializerList);
}

// ----------------------------------------------------------------
// Function:	~FArray
// Description:	N/A
// ----------------------------------------------------------------
template <typename T, uint TMemAlignment>
FArray<T, TMemAlignment>::~FArray()
{
	ClearAndDeallocate();
}

// ----------------------------------------------------------------
// Function:	SetUserMemory
// Description:	N/A
// ----------------------------------------------------------------
template <typename T, uint TMemAlignment>
void FArray<T, TMemAlignment>::SetUserMemory(void* pMem, uint nBytes, bool bAllowHeapGrow)
{
	ClearAndDeallocate();

	m_pData = (T*)pMem;
	m_Capacity = nBytes / sizeof(T);
	m_bUserAllocated = true;
	m_bUserAllowHeapGrow = bAllowHeapGrow;
}

// ----------------------------------------------------------------
// Function:	InsertAt
// Description:	N/A
// ----------------------------------------------------------------
template <typename T, uint TMemAlignment>
void FArray<T, TMemAlignment>::InsertAt(int iIndex, const T& Value)
{
	InternalExpand(1, true);
	F_ASSERT(IsValidIndex(iIndex));

	if (m_Num == 1)
	{
		// First
		CopyConstruct(m_pData[0], Value);
	}
	else if (iIndex == int(m_Num) - 1)
	{
		// Last
		CopyConstruct(m_pData[m_Num - 1], Value);
	}
	else if (m_Num > 1)
	{
		MoveConstruct(m_pData[m_Num - 1], m_pData[m_Num - 2]);

		for (int i = m_Num - 3; i >= iIndex; i--)
			m_pData[i + 1] = FMove(m_pData[i]);

		Destruct(m_pData[iIndex]);
		CopyConstruct(m_pData[iIndex], Value);
	}
}

// ----------------------------------------------------------------
// Function:	InsertAt
// Description:	N/A
// ----------------------------------------------------------------
template <typename T, uint TMemAlignment>
void FArray<T, TMemAlignment>::InsertAt(int iIndex, T&& Value)
{
	InternalExpand(1, true);
	F_ASSERT(IsValidIndex(iIndex));

	if (m_Num == 1)
	{
		// First
		MoveConstruct(m_pData[0], Value);
	}
	else if (iIndex == int(m_Num) - 1)
	{
		// Last
		MoveConstruct(m_pData[m_Num - 1], Value);
	}
	else if (m_Num > 1)
	{
		MoveConstruct(m_pData[m_Num - 1], m_pData[m_Num - 2]);

		for (int i = m_Num - 3; i >= iIndex; i--)
			m_pData[i + 1] = FMove(m_pData[i]);

		Destruct(m_pData[iIndex]);
		MoveConstruct(m_pData[iIndex], Value);
	}
}

// ----------------------------------------------------------------
// Function:	Append
// Description:	N/A
// ----------------------------------------------------------------
template <typename T, uint TMemAlignment>
F_INLINE void FArray<T, TMemAlignment>::Append(const T* pValues, uint Length)
{
	InternalExpand(Length, true);
	CopyConstructRange(m_pData, m_Num - Length, m_Num, pValues);
}

// ----------------------------------------------------------------
// Function:	Append
// Description:	N/A
// ----------------------------------------------------------------
template <typename T, uint TMemAlignment>
F_INLINE void FArray<T, TMemAlignment>::Append(const FArray<T, TMemAlignment>& v)
{
	Append(v.GetPtr(), v.GetNum());
}

// ----------------------------------------------------------------
// Function:	Append
// Description:	N/A
// ----------------------------------------------------------------
template <typename T, uint TMemAlignment>
F_INLINE void FArray<T, TMemAlignment>::Append(const std::initializer_list<T>& InitializerList)
{
	if (InitializerList.size() > 0)
		Append(InitializerList.begin(), (int)InitializerList.size());
}

// ----------------------------------------------------------------
// Function:	PushBack
// Description:	N/A
// ----------------------------------------------------------------
template <typename T, uint TMemAlignment>
F_INLINE int FArray<T, TMemAlignment>::PushBack(const T& Value)
{
	Expand(1, Value);
	return m_Num - 1;
}

// ----------------------------------------------------------------
// Function:	PushBack
// Description:	N/A
// ----------------------------------------------------------------
template <typename T, uint TMemAlignment>
F_INLINE int FArray<T, TMemAlignment>::PushBack(T&& Value)
{
	InternalExpand(1, true);
	MoveConstruct(m_pData[m_Num - 1], Value);
	return m_Num - 1;
}

// ----------------------------------------------------------------
// Function:	RemoveAt
// Description:	N/A
// ----------------------------------------------------------------
template <typename T, uint TMemAlignment>
void FArray<T, TMemAlignment>::RemoveAt(int iIndex)
{
	F_ASSERT(IsValidIndex(iIndex));

	for (uint i = iIndex; i < m_Num - 1; i++)
		m_pData[i] = FMove(m_pData[i + 1]);

	Shrink(1);
}

// ----------------------------------------------------------------
// Function:	RemoveAtSwap
// Description:	O(1) erase. Does not preserve order!
// ----------------------------------------------------------------
template <typename T, uint TMemAlignment>
void FArray<T, TMemAlignment>::RemoveAtSwap(int iIndex)
{
	F_ASSERT(IsValidIndex(iIndex));

	if (iIndex != int(m_Num) - 1)
		m_pData[iIndex] = FMove(m_pData[m_Num - 1]);

	Shrink(1);
}

// ----------------------------------------------------------------
// Function:	Remove
// Description:	N/A
// ----------------------------------------------------------------
template <typename T, uint TMemAlignment>
bool FArray<T, TMemAlignment>::Remove(const T& Elem)
{
	for (uint i = 0; i < m_Num; i++)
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
// Description:	N/A
// ----------------------------------------------------------------
template <typename T, uint TMemAlignment>
bool FArray<T, TMemAlignment>::RemoveSwap(const T& Elem)
{
	for (uint i = 0; i < m_Num; i++)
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
// Description:	N/A
// ----------------------------------------------------------------
template <typename T, uint TMemAlignment>
F_INLINE T FArray<T, TMemAlignment>::PopBack()
{
	F_ASSERT(m_Num > 0);
	const T Last = FMove(m_pData[m_Num - 1]);
	Shrink(1);
	return Last;
}

// ----------------------------------------------------------------
// Function:	Clear
// Description:	N/A
// ----------------------------------------------------------------
template <typename T, uint TMemAlignment>
F_INLINE void FArray<T, TMemAlignment>::Clear()
{
	DestructRange(m_pData, 0, m_Num);
	m_Num = 0;
}

// ----------------------------------------------------------------
// Function:	ClearAndDeallocate
// Description:	N/A
// ----------------------------------------------------------------
template <typename T, uint TMemAlignment>
F_INLINE void FArray<T, TMemAlignment>::ClearAndDeallocate()
{
	Clear();
	InternalDeallocate();
}

// ----------------------------------------------------------------
// Function:	OptimizeCapacity
// Description:	N/A
// ----------------------------------------------------------------
template <typename T, uint TMemAlignment>
F_INLINE void FArray<T, TMemAlignment>::OptimizeCapacity()
{
	InternalAllocate(m_Num, true);
}

// ----------------------------------------------------------------
// Function:	SetMemoryZero
// Description:	N/A
// ----------------------------------------------------------------
template <typename T, uint TMemAlignment>
F_INLINE void FArray<T, TMemAlignment>::SetMemoryZero()
{
	if (std::is_trivial<T>())
		FMemory::Zero(GetPtr(), GetByteSize());
	else
		F_BREAKPOINT; // Will not zero non-POD array
}

// ----------------------------------------------------------------
// Function:	SetNum
// Description:	N/A
// ----------------------------------------------------------------
template <typename T, uint TMemAlignment>
void FArray<T, TMemAlignment>::SetNum(int Num, const T& DefaultValue)
{
	F_ASSERT(Num >= 0);

	if (uint(Num) > m_Num)
	{
		const uint NewNum = uint(Num) - m_Num;
		InternalExpand(NewNum, false);
		CopyConstructRange(m_pData, m_Num - NewNum, m_Num, DefaultValue);
	}
	else if (uint(Num) < m_Num)
	{
		Shrink(m_Num - uint(Num));
	}
}

// ----------------------------------------------------------------
// Function:	Expand
// Description:	N/A
// ----------------------------------------------------------------
template <typename T, uint TMemAlignment>
F_INLINE void FArray<T, TMemAlignment>::Expand(int n, const T& DefaultValue)
{
	F_ASSERT(n > 0);
	InternalExpand(n, true);
	CopyConstructRange(m_pData, m_Num - n, m_Num, DefaultValue);
}

// ----------------------------------------------------------------
// Function:	Shrink
// Description:	N/A
// ----------------------------------------------------------------
template <typename T, uint TMemAlignment>
F_INLINE void FArray<T, TMemAlignment>::Shrink(int n)
{
	F_ASSERT(n > 0 && n <= int(m_Num));
	DestructRange(m_pData, m_Num - n, m_Num);
	InternalShrink(n);
}

// ----------------------------------------------------------------
// Function:	Reserve
// Description:	N/A
// ----------------------------------------------------------------
template <typename T, uint TMemAlignment>
F_INLINE void FArray<T, TMemAlignment>::Reserve(int Capacity)
{
	if (Capacity > int(m_Capacity))
		InternalAllocate(Capacity);
}

// ----------------------------------------------------------------
// Function:	Find
// Description:	N/A
// ----------------------------------------------------------------
template <typename T, uint TMemAlignment>
FValidatedIndex FArray<T, TMemAlignment>::Find(const T& v) const
{
	for (int i = 0; i < GetNum(); i++)
	{
		if (m_pData[i] == v)
			return i;
	}

	return FValidatedIndex();
}

// ----------------------------------------------------------------
// Function:	Swap
// Description:	N/A
// ----------------------------------------------------------------
template <typename T, uint TMemAlignment>
F_INLINE void FArray<T, TMemAlignment>::Swap(int i0, int i1)
{
	F_ASSERT(IsValidIndex(i0) && IsValidIndex(i1));

	if (i0 != i1)
		FSwap(m_pData[i0], m_pData[i1]);
}

// ----------------------------------------------------------------
// Function:	Sort
// Description:	N/A
// ----------------------------------------------------------------
template <typename T, uint TMemAlignment>
void FArray<T, TMemAlignment>::Sort()
{
	Sort([](const T& A, const T& B, void*) { return A < B; }, nullptr);
}

// ----------------------------------------------------------------
// Function:	Sort
// Description:	N/A
// ----------------------------------------------------------------
template <typename T, uint TMemAlignment>
void FArray<T, TMemAlignment>::Sort(bool (*pfnLessThan)(const T&, const T&, void*), void* pContext)
{
	QuickSort(0, m_Num - 1, pfnLessThan, pContext);
}

// ----------------------------------------------------------------
// Function:	BinarySearch
// Description:	N/A
// ----------------------------------------------------------------
template <typename T, uint TMemAlignment>
bool FArray<T, TMemAlignment>::BinarySearch(const T& Value, uint* piIndex) const
{
	const int iLow = LowerBound([&Value](const T& Element) { return Element < Value; }).GetValueOr(GetNum());

	if (piIndex)
		*piIndex = iLow;

	return iLow < GetNum() && m_pData[iLow] == Value;
}

// ----------------------------------------------------------------
// Function:	Find
// Description:	N/A
// ----------------------------------------------------------------
template <typename T, uint TMemAlignment>
template <typename TPredicate> requires FConcept::Predicate<TPredicate, const T&>
FValidatedIndex FArray<T, TMemAlignment>::Find(TPredicate Predicate) const
{
	for (int i = 0; i < GetNum(); i++)
	{
		if (Predicate((*this)[i]))
			return i;
	}

	return FValidatedIndex();
}

// ----------------------------------------------------------------
// Function:	LowerBound
// Description:	N/A
// ----------------------------------------------------------------
template <typename T, uint TMemAlignment>
template <typename TPredicate>
FValidatedIndex FArray<T, TMemAlignment>::LowerBound(TPredicate LessThan) const
{
	int iHigh = GetNum();
	int iLow = 0;

	while (iLow < iHigh)
	{
		const int iMid = (iLow + iHigh) / 2;

		if (LessThan(m_pData[iMid]))
			iLow = iMid + 1;
		else
			iHigh = iMid;
	}

	if (iLow < GetNum())
		return iLow;

	return FValidatedIndex();
}

// ----------------------------------------------------------------
// Function:	GetFirst
// Description:	N/A
// ----------------------------------------------------------------
template <typename T, uint TMemAlignment>
F_INLINE constexpr T& FArray<T, TMemAlignment>::GetFirst()
{
	F_ASSERT(m_Num > 0);
	return m_pData[0];
}

// ----------------------------------------------------------------
// Function:	GetFirst
// Description:	N/A
// ----------------------------------------------------------------
template <typename T, uint TMemAlignment>
F_INLINE constexpr const T& FArray<T, TMemAlignment>::GetFirst() const
{
	F_ASSERT(m_Num > 0);
	return m_pData[0];
}

// ----------------------------------------------------------------
// Function:	GetLast
// Description:	N/A
// ----------------------------------------------------------------
template <typename T, uint TMemAlignment>
F_INLINE constexpr T& FArray<T, TMemAlignment>::GetLast()
{
	F_ASSERT(m_Num > 0);
	return m_pData[m_Num - 1];
}

// ----------------------------------------------------------------
// Function:	GetLast
// Description:	N/A
// ----------------------------------------------------------------
template <typename T, uint TMemAlignment>
F_INLINE constexpr const T& FArray<T, TMemAlignment>::GetLast() const
{
	F_ASSERT(m_Num > 0);
	return m_pData[m_Num - 1];
}

// ----------------------------------------------------------------
// Function:	operator =
// Description:	N/A
// ----------------------------------------------------------------
template <typename T, uint TMemAlignment>
void FArray<T, TMemAlignment>::operator = (const FArray<T, TMemAlignment>& Other) noexcept
{
	if (this != &Other)
	{
		Clear();
		Append(Other);
	}
}

// ----------------------------------------------------------------
// Function:	operator =
// Description:	N/A
// ----------------------------------------------------------------
template <typename T, uint TMemAlignment>
void FArray<T, TMemAlignment>::operator = (FArray<T, TMemAlignment>&& rOther) noexcept
{
	if (this != &rOther)
	{
		const bool bCanDeallocate = !m_bUserAllocated || m_bUserAllowHeapGrow;
		const bool bCanMove = !rOther.m_bUserAllocated && bCanDeallocate;

		if (bCanMove)
		{
			ClearAndDeallocate();

			m_Num = rOther.m_Num;
			m_pData = rOther.m_pData;
			m_Capacity = rOther.m_Capacity;
			m_bUserAllocated = false;

			rOther.m_Num = 0;
			rOther.m_Capacity = 0;
			rOther.m_pData = nullptr;
		}
		else
		{
			*this = rOther;
		}
	}
}

// ----------------------------------------------------------------
// Function:	operator ==
// Description:	N/A
// ----------------------------------------------------------------
template <typename T, uint TMemAlignment>
constexpr bool FArray<T, TMemAlignment>::operator == (const FArray<T, TMemAlignment>& v) const
{
	if (m_Num != v.m_Num)
		return false;

	for (uint i = 0; i < m_Num; i++)
	{
		if (m_pData[i] != v.m_pData[i])
			return false;
	}

	return true;
}

// ----------------------------------------------------------------
// Function:	operator []
// Description:	N/A
// ----------------------------------------------------------------
template <typename T, uint TMemAlignment>
F_INLINE constexpr T& FArray<T, TMemAlignment>::operator [] (int i)
{
	F_ASSERT(IsValidIndex(i));
	return m_pData[i];
}

// ----------------------------------------------------------------
// Function:	operator []
// Description:	N/A
// ----------------------------------------------------------------
template <typename T, uint TMemAlignment>
F_INLINE constexpr const T& FArray<T, TMemAlignment>::operator [] (int i) const
{
	F_ASSERT(IsValidIndex(i));
	return m_pData[i];
}

// ----------------------------------------------------------------
// Function:	QuickSort
// Description:	N/A
// ----------------------------------------------------------------
template <typename T, uint TMemAlignment>
void FArray<T, TMemAlignment>::QuickSort(int i0, int i1, bool (*pfnLessThan)(const T&, const T&, void*), void* pContext)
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
// Description:	N/A
// ----------------------------------------------------------------
template <typename T, uint TMemAlignment>
F_INLINE void FArray<T, TMemAlignment>::InternalExpand(uint n, bool bRoundCapacity)
{
	const uint NewNum = m_Num + n;
	if (NewNum > m_Capacity)
	{
		const uint NewCapacity = bRoundCapacity ? FMax(8u, FMath::CeilPowerOfTwo(NewNum)) : NewNum;
		InternalAllocate(NewCapacity);
	}

	m_Num = NewNum;
}

// ----------------------------------------------------------------
// Function:	InternalShrink
// Description:	N/A
// ----------------------------------------------------------------
template <typename T, uint TMemAlignment>
F_INLINE void FArray<T, TMemAlignment>::InternalShrink(uint n)
{
	F_ASSERT(n <= m_Num);
	m_Num -= n;
}

// ----------------------------------------------------------------
// Function:	InternalAllocate
// Description:	N/A
// ----------------------------------------------------------------
template <typename T, uint TMemAlignment>
void FArray<T, TMemAlignment>::InternalAllocate(uint Capacity, bool bAllowShrink)
{
	F_ASSERT(Capacity >= m_Num);

	if (Capacity == m_Capacity)
		return;
	if (Capacity < m_Capacity && (m_bUserAllocated || !bAllowShrink))
		return;
	if (Capacity > m_Capacity && (m_bUserAllocated && !m_bUserAllowHeapGrow))
		F_ERROR_OUTOFMEMORY;

	if (Capacity > 0)
	{
		T* pData;

		// Allocate new memory
		if constexpr (TMemAlignment > 0)
			pData = (T*)FMemory::AllocAligned(sizeof(T) * Capacity, TMemAlignment);
		else
			pData = (T*)FMemory::Alloc(sizeof(T) * Capacity);

		if (m_pData)
		{
			// Move existing values
			F_ASSUME(m_Num <= Capacity);
			for (uint i = 0; i < m_Num; i++)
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
// Description:	N/A
// ----------------------------------------------------------------
template <typename T, uint TMemAlignment>
void FArray<T, TMemAlignment>::InternalDeallocate()
{
	if (m_pData && !m_bUserAllocated)
	{
		if constexpr (TMemAlignment > 0)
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
// Description:	N/A
// ----------------------------------------------------------------
template <typename T, uint TMemAlignment>
F_INLINE void FArray<T, TMemAlignment>::CopyConstruct(T& rDst, const T& Src)
{
	if (std::is_trivial<T>())
		rDst = Src;
	else
		FCopyConstruct(rDst, Src);
}

// ----------------------------------------------------------------
// Function:	MoveConstruct
// Description:	N/A
// ----------------------------------------------------------------
template <typename T, uint TMemAlignment>
F_INLINE void FArray<T, TMemAlignment>::MoveConstruct(T& rDst, T& rSrc)
{
	if (std::is_trivial<T>())
		rDst = rSrc;
	else
		FMoveConstruct(rDst, rSrc);
}

// ----------------------------------------------------------------
// Function:	CopyConstructRange
// Description:	N/A
// ----------------------------------------------------------------
template <typename T, uint TMemAlignment>
F_INLINE void FArray<T, TMemAlignment>::CopyConstructRange(T* pPtr, int iStart, int iEnd, const T& Value)
{
	if (std::is_trivial<T>())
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
// Description:	N/A
// ----------------------------------------------------------------
template <typename T, uint TMemAlignment>
F_INLINE void FArray<T, TMemAlignment>::CopyConstructRange(T* pPtr, int iStart, int iEnd, const T* pValues)
{
	if (std::is_trivial<T>())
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
// Description:	N/A
// ----------------------------------------------------------------
template <typename T, uint TMemAlignment>
F_INLINE void FArray<T, TMemAlignment>::Destruct(T& rValues)
{
	if (!std::is_trivially_destructible<T>())
		FDestruct(rValues);
}

// ----------------------------------------------------------------
// Function:	Destruct
// Description:	N/A
// ----------------------------------------------------------------
template <typename T, uint TMemAlignment>
F_INLINE void FArray<T, TMemAlignment>::DestructRange(T* pValues, int iStart, int iEnd)
{
	if (!std::is_trivially_destructible<T>())
	{
		for (int i = iStart; i < iEnd; i++)
			FDestruct(pValues[i]);
	}
}

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

// ----------------------------------------------------------------
// Class:		FArrayInplace
// Description:	Array using inplace memory (stack)
// ----------------------------------------------------------------
template <typename T, int TCapacity, bool THeapGrow = false>
class FArrayInplace : public FArray<T>
{
	static_assert(TCapacity > 0, "TCapacity must be greater than 0");

public:
	FArrayInplace() : FArray<T>(m_aStaticData, sizeof(m_aStaticData), THeapGrow) { }
	FArrayInplace(const FArrayInplace<T, TCapacity, THeapGrow>& Other);
	FArrayInplace(FArrayInplace<T, TCapacity, THeapGrow>&&) noexcept;
	FArrayInplace(const std::initializer_list<T>& InitializerList);
	~FArrayInplace() = default;

	// Copies the content of another array structure
	F_INLINE void operator = (const FArrayInplace<T, TCapacity, THeapGrow>& v) noexcept { FArray<T>::operator = (v); }
	// Moves the content from another array structure
	F_INLINE void operator = (FArrayInplace<T, TCapacity, THeapGrow>&& v) noexcept { FArray<T>::operator = (FMove(v)); }

private:
	alignas(T) uint8 m_aStaticData[TCapacity * sizeof(T)];
};

// ----------------------------------------------------------------
// Function:	FArrayInplace
// Description:	N/A
// ----------------------------------------------------------------
template <typename T, int TCapacity, bool THeapGrow>
F_INLINE FArrayInplace<T, TCapacity, THeapGrow>::FArrayInplace(const FArrayInplace<T, TCapacity, THeapGrow>& Other)
	: FArray<T>(m_aStaticData, sizeof(m_aStaticData), THeapGrow)
{
	*this = Other;
}

// ----------------------------------------------------------------
// Function:	FArrayInplace
// Description:	N/A
// ----------------------------------------------------------------
template <typename T, int TCapacity, bool THeapGrow>
F_INLINE FArrayInplace<T, TCapacity, THeapGrow>::FArrayInplace(FArrayInplace<T, TCapacity, THeapGrow>&& rOther) noexcept
	: FArray<T>(m_aStaticData, sizeof(m_aStaticData), THeapGrow)
{
	*this = FMove(rOther);
}

// ----------------------------------------------------------------
// Function:	FArrayInplace
// Description:	N/A
// ----------------------------------------------------------------
template <typename T, int TCapacity, bool THeapGrow>
F_INLINE FArrayInplace<T, TCapacity, THeapGrow>::FArrayInplace(const std::initializer_list<T>& InitializerList)
	: FArray<T>(m_aStaticData, sizeof(m_aStaticData), THeapGrow)
{
	Append(InitializerList);
}

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

// ----------------------------------------------------------------
// Class:		FFixedArray
// Description:	Array with fixed size. I don't like this, remove!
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
