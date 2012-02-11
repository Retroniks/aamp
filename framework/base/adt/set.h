// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// File: set.h
//
// Copyright (C) Markus Buretorp
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

#pragma once

#include "array.h"

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Class:		FSet
// Description: Wrapper around FArray to hold unique elements only
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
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

	bool IsEmpty() const { return m_Array.IsEmpty(); }
	int GetLength() const	{ return m_Array.GetLength(); }
	T& GetFirst() { return m_Array.GetFist(); }
	T& GetLast() { return m_Array.GetLast(); }
	const T& GetFirst() const	{ return m_Array.GetFirst(); }
	const T& GetLast() const { return m_Array.GetLast(); }

	T* GetPtr() { return m_Array.GetPtr(); }
	const T* GetPtr() const { return m_Array.GetPtr(); }

	T& operator [] (int i) { return m_Array[i]; }
	const T& operator [] (int i) const { return m_Array[i]; }
	void operator = (const FSet<T, TArray>& Set) { m_Array = Set.m_Array; }

private:
	TArray m_Array;
};

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	Insert
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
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
