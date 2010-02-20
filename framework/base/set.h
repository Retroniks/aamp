// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// File: set.h
//
// Copyright (C) Markus Buretorp
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

#ifndef FRAMEWORK_SET
#define FRAMEWORK_SET

#include "base.h"
#include "array.h"

namespace NFramework
{
	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	// Class:		TSet
	// Description: N/A
	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	template <typename T>
	class TSet
	{
	public:
		void				Clear();
		bool				Insert(const T &Elem);
		bool				Remove(const T &Elem);
		void				PopBack()									{ m_Array.PopBack(); }

		void				DeleteClear();
		void				ArrayDeleteClear();

		bool				IsEmpty()							const	{ return m_Array.IsEmpty(); }
		int					GetSize()							const	{ return m_Array.GetSize(); }
		T&					GetFirst()									{ return m_Array.GetFist(); }
		const T&			GetFirst()							const	{ return m_Array.GetFirst(); }
		T&					GetLast()									{ return m_Array.GetLast(); }
		const T&			GetLast()							const	{ return m_Array.GetLast(); }
		const TArray<T>&	GetArray()							const	{ return m_Array; }

		T&					operator [] (int i)							{ return m_Array[i]; }
		const T&			operator [] (int i)					const	{ return m_Array[i]; }
		void				operator = (const TSet<T> &Set)				{ m_Array = Set.m_Array; }

	private:
		TArray<T>			m_Array;
	};

	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	// Function:	Clear
	// Description: N/A
	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	template <typename T>
	void NFramework::TSet<T>::Clear()
	{
		m_Array.Clear();
	}

	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	// Function:	Insert
	// Description: N/A
	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	template <typename T>
	bool NFramework::TSet<T>::Insert(const T &Elem)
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
	template <typename T>
	bool NFramework::TSet<T>::Remove(const T &Elem)
	{
		return m_Array.Remove(Elem);
	}

	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	// Function:	DeleteClear
	// Description: N/A
	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	template <typename T>
	void NFramework::TSet<T>::DeleteClear()
	{
		m_Array.DeleteClear();
	}

	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	// Function:	ArrayDeleteClear
	// Description: N/A
	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	template <typename T>
	void NFramework::TSet<T>::ArrayDeleteClear()
	{
		m_Array.ArrayDeleteClear();
	}
}

#endif
