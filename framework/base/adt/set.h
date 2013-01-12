// ----------------------------------------------------------------
// File: set.h
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#pragma once

#include "array.h"

// ----------------------------------------------------------------
// Class:		FSet
// Description: Wrapper around FArray to hold unique elements only
// ----------------------------------------------------------------
template <typename T, typename TArray = FArray<T> >
class FSet
{
public:
	// Clear all elements
	void Clear() { m_Array.Clear(); }
	// Insert element if not found
	bool Insert(const T& Elem);
	// Remove element
	bool Remove(const T& Elem) { return m_Array.Remove(Elem); }
	// Removes the last element
	void PopBack() { m_Array.PopBack(); }

	// Returns a reference to the i'th element
	F_FORCEINLINE T& operator [] (int i) { return m_Array[i]; }
	// Returns a const reference to the i'th element
	F_FORCEINLINE const T& operator [] (int i) const { return m_Array[i]; }
	// Copies the content of another set structure
	void operator = (const FSet<T, TArray>& Set) { m_Array = Set.m_Array; }

	F_FORCEINLINE T& GetLast()				{ return m_Array.GetLast(); }
	F_FORCEINLINE T& GetFirst()				{ return m_Array.GetFirst(); }
	F_FORCEINLINE const T& GetLast() const	{ return m_Array.GetLast(); }
	F_FORCEINLINE const T& GetFirst() const	{ return m_Array.GetFirst(); }
	F_FORCEINLINE int GetLength() const		{ return m_Array.GetLength(); }
	F_FORCEINLINE bool IsEmpty() const		{ return m_Array.IsEmpty(); }
	F_FORCEINLINE const T* GetPtr() const	{ return m_Array.GetPtr(); }
	F_FORCEINLINE T* GetPtr()				{ return m_Array.GetPtr(); }

private:
	TArray m_Array;
};

// ----------------------------------------------------------------
// Function:	Insert
// Description: N/A
// ----------------------------------------------------------------
template <typename T, typename TArray>
bool FSet<T, TArray>::Insert(const T& Elem)
{
	for (int i = 0; i < m_Array.GetLength(); i++)
	{
		if (m_Array[i] == Elem)
			return false;
	}

	m_Array.PushBack(Elem);

	return true;
}
