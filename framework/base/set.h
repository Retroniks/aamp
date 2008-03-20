// ----------------------------------------------------------------
// File: set.h
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#ifndef FRAMEWORK_SET
#define FRAMEWORK_SET

#include "base.h"
#include "vector.h"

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

		int					GetLength()							const	{ return m_Vector.GetLength(); }
		const TVector<T>&	GetAsVector()						const	{ return m_Vector; }

		T&					operator [] (int i)							{ return m_Vector[i]; }
		const T&			operator [] (int i)					const	{ return m_Vector[i]; }
		void				operator = (const TSet<T> &Set)				{ m_Vector = Set.m_Vector; }

	private:
		TVector<T> m_Vector;
	};

	// ----------------------------------------------------------------
	// Name:		Clear
	// Description: None
	// ----------------------------------------------------------------
	template <typename T>
	void NFramework::TSet<T>::Clear()
	{
		m_Vector.Clear();
	}

	// ----------------------------------------------------------------
	// Name:		Insert
	// Description: None
	// ----------------------------------------------------------------
	template <typename T>
	bool NFramework::TSet<T>::Insert(const T &Elem)
	{
		if (m_Vector.IsEmpty())
		{
			m_Vector.InsertLast(Elem);
		}
		else
		{
			for (int i = 0; i < GetLength(); i++)
			{
				const T &e = m_Vector[i];

				if (m_Vector[i] > Elem)
					m_Vector.InsertByIndex(i, Elem);
				else if (e == Elem)
					return false;
			}
		}

		return true;
	}

	// ----------------------------------------------------------------
	// Name:		Erase
	// Description: None
	// ----------------------------------------------------------------
	template <typename T>
	bool NFramework::TSet<T>::Erase(const T &Elem)
	{
		return m_Vector.EraseElement(Elem);
	}

	// ----------------------------------------------------------------
	// Name:		DeleteAndClear
	// Description: None
	// ----------------------------------------------------------------
	template <typename T>
	void NFramework::TSet<T>::DeleteAndClear()
	{
		m_Vector.DeleteAndClear();
	}

	// ----------------------------------------------------------------
	// Name:		ArrayDeleteAndClear
	// Description: None
	// ----------------------------------------------------------------
	template <typename T>
	void NFramework::TSet<T>::ArrayDeleteAndClear()
	{
		m_Vector.ArrayDeleteAndClear();
	}
}

#endif
