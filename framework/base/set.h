// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// File: set.h
//
// Copyright (C) Markus Buretorp
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

#pragma once

#include "base.h"
#include "array.h"

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Class:		FSet
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
template <typename T, typename TArray = FArray<T> >
class FSet
{
public:
	void Clear();
	bool Insert(const T& Elem);
	bool Remove(const T& Elem);
	void PopBack()										{ m_Array.PopBack(); }

	bool IsEmpty()								const	{ return m_Array.IsEmpty(); }
	int GetSize()								const	{ return m_Array.GetSize(); }
	T& GetFirst()										{ return m_Array.GetFist(); }
	const T& GetFirst()							const	{ return m_Array.GetFirst(); }
	T& GetLast()										{ return m_Array.GetLast(); }
	const T& GetLast()							const	{ return m_Array.GetLast(); }
	
	T* GetPtr()											{ return m_Array.GetPtr(); }
	const T* GetPtr()							const	{ return m_Array.GetPtr(); }

	T& operator [] (int i)								{ return m_Array[i]; }
	const T& operator [] (int i)				const	{ return m_Array[i]; }
	void operator = (const FSet<T, TArray>& Set)		{ m_Array = Set.m_Array; }

private:
	TArray m_Array;
};

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	Clear
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
template <typename T, typename TArray>
void FSet<T, TArray>::Clear()
{
	m_Array.Clear();
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	Insert
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
template <typename T, typename TArray>
bool FSet<T, TArray>::Insert(const T& Elem)
{
	// FIXME: Use binary search as TMap do
	if (m_Array.IsNotEmpty())
	{
		for (int i = 0; i < m_Array.GetSize(); i++)
		{
			if (m_Array[i] > Elem)
			{
				m_Array.InsertAt(i, Elem);
				return true;
			}
			else if (m_Array[i] == Elem)
				return false;
		}
	}

	m_Array.PushBack(Elem);

	return true;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	Remove
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
template <typename T, typename TArray>
bool FSet<T, TArray>::Remove(const T& Elem)
{
	return m_Array.Remove(Elem);
}
