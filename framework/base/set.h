// ----------------------------------------------------------------
// File: set.h
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#ifndef FRAMEWORK_SET
#define FRAMEWORK_SET

#include "base.h"
#include "array.h"

namespace NFramework
{
	template <typename T>
	class TSet
	{
	public:
		void				Clear();
		bool				Insert(const T &Elem);
		bool				Erase(const T &Elem);

		void				DeleteAndClear();
		void				ArrayDeleteAndClear();

		int					GetLength()							const	{ return m_Array.GetLength(); }
		const TArray<T>&	GetArray()							const	{ return m_Array; }

		T&					operator [] (int i)							{ return m_Array[i]; }
		const T&			operator [] (int i)					const	{ return m_Array[i]; }
		void				operator = (const TSet<T> &Set)				{ m_Array = Set.m_Array; }

	private:
		TArray<T>			m_Array;
	};

	// ----------------------------------------------------------------
	// Name:		Clear
	// Description: None
	// ----------------------------------------------------------------
	template <typename T>
	void NFramework::TSet<T>::Clear()
	{
		m_Array.Clear();
	}

	// ----------------------------------------------------------------
	// Name:		Insert
	// Description: None
	// ----------------------------------------------------------------
	template <typename T>
	bool NFramework::TSet<T>::Insert(const T &Elem)
	{
		if (!m_Array.IsEmpty())
		{
			for (int i = 0; i < GetLength(); i++)
			{
				if (m_Array[i] > Elem)
					m_Array.InsertByIndex(i, Elem);
				else if (m_Array[i] == Elem)
					return false;
			}
		}
		else
			m_Array.InsertLast(Elem);

		return true;
	}

	// ----------------------------------------------------------------
	// Name:		Erase
	// Description: None
	// ----------------------------------------------------------------
	template <typename T>
	bool NFramework::TSet<T>::Erase(const T &Elem)
	{
		return m_Array.EraseElement(Elem);
	}

	// ----------------------------------------------------------------
	// Name:		DeleteAndClear
	// Description: None
	// ----------------------------------------------------------------
	template <typename T>
	void NFramework::TSet<T>::DeleteAndClear()
	{
		m_Array.DeleteAndClear();
	}

	// ----------------------------------------------------------------
	// Name:		ArrayDeleteAndClear
	// Description: None
	// ----------------------------------------------------------------
	template <typename T>
	void NFramework::TSet<T>::ArrayDeleteAndClear()
	{
		m_Array.ArrayDeleteAndClear();
	}
}

#endif
