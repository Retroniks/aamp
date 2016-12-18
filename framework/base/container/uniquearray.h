// ----------------------------------------------------------------
// File: uniquearray.h
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#pragma once

#include "array.h"

// ----------------------------------------------------------------
// Class:		FUniqueArray
// Description: Wrapper around FArray to hold unique elements only
// ----------------------------------------------------------------
template <typename T, typename TArray = FArray<T> >
class FUniqueArray
{
public:
	// Constructs an empty array
	FUniqueArray() { }
	// Constructs a copy of another array
	FUniqueArray(const FUniqueArray<T, TArray>& Other) : m_Array(Other.m_Array) { }
	// Constructs a from rvalue reference
	FUniqueArray(FUniqueArray<T, TArray>&& rOther) : m_Array(FRValueCast(rOther.m_Array)) { }

	// Clear all elements
	void Clear() { m_Array.Clear(); }
	// Ensures no reallocation occurs for any size less than the specified
	void Reserve(int Capacity) { m_Array.Reserve(Capacity); }
	// Insert element and returns true if successful or false if already existing
	bool Insert(const T& Elem);
	// Remove element
	bool Remove(const T& Elem);
	// Removes the last element
	void PopBack() { m_Array.PopBack(); }
	// Returns true if the specified element exists in this set
	bool Exists(const T& Elem) const { return m_Array.BinarySearch(Elem, nullptr); }

	// Returns a reference to the i'th element
	F_FORCEINLINE T& operator [] (int i) { return m_Array[i]; }
	// Returns a const reference to the i'th element
	F_FORCEINLINE const T& operator [] (int i) const { return m_Array[i]; }
	// Copies the content of another set structure
	F_FORCEINLINE void operator = (const FUniqueArray<T, TArray>& Other) { m_Array = Other.m_Array; }
	// Moves the content from another set structure
	F_FORCEINLINE void operator = (FUniqueArray<T, TArray>&& Other) { FMove(m_Array, Other.m_Array); }
	// Compares this array with the other array
	F_FORCEINLINE bool operator == (const FUniqueArray<T, TArray>& Other) const { return m_Array == Other.m_Array; }

	// Returns a reference to the first element
	F_FORCEINLINE const T& GetFirst() const { return m_Array.GetFirst(); }
	// Returns a reference to the last element
	F_FORCEINLINE const T& GetLast() const { return m_Array.GetLast(); }
	// Returns a pointer to the first element of the array
	F_FORCEINLINE const T* GetPtr() const { return m_Array.GetPtr(); }
	// Returns the number of elements in the array
	F_FORCEINLINE int GetNum() const { return m_Array.GetNum(); }
	// Returns the internal array
	F_FORCEINLINE const TArray& GetArray() const { return m_Array; }
	// Returns true if this array is empty
	F_FORCEINLINE bool IsEmpty() const { return m_Array.IsEmpty(); }
	// Returns true if this array is non-empty
	F_FORCEINLINE bool IsNonEmpty() const { return m_Array.IsNonEmpty(); }

	// Compatibility with range-based for loops in C++11
	const T* begin() const { return GetPtr(); }
	const T* end() const { return GetPtr() + GetNum(); }

private:
	TArray m_Array;
};

// ----------------------------------------------------------------
// Function:	Insert
// Description: N/A
// ----------------------------------------------------------------
template <typename T, typename TArray>
bool FUniqueArray<T, TArray>::Insert(const T& Elem)
{
	int iPosition;
	if (m_Array.BinarySearch(Elem, &iPosition))
		return false;

	m_Array.InsertAt(iPosition, Elem);

	return true;
}

// ----------------------------------------------------------------
// Function:	Remove
// Description: N/A
// ----------------------------------------------------------------
template <typename T, typename TArray>
bool FUniqueArray<T, TArray>::Remove(const T& Elem)
{
	int iPosition;
	if (!m_Array.BinarySearch(Elem, &iPosition))
		return false;

	m_Array.RemoveAt(iPosition);

	return true;
}
