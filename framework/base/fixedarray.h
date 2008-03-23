// ----------------------------------------------------------------
// File: fixedarray.h
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#ifndef FRAMEWORK_FIXEDARRAY
#define FRAMEWORK_FIXEDARRAY

#include "base.h"

namespace NFramework
{
	template <typename T>
	class TFixedArray
	{
	public:
		//
		TFixedArray()
		{
			m_pData		= 0x0;
			m_Length	= 0;
		}

		//
		explicit TFixedArray(int Length)
		{
			m_pData		= 0x0;
			m_Length	= 0;

			Resize(Length);
		}

		//
		TFixedArray(const TFixedArray<T> &v)
		{
			m_Length = v.m_Length;

			if (m_Length)
				m_pData	= new T [m_Length];
			else
				m_pData = 0x0;

			for (int i = 0; i < m_Length; i++)
				m_pData[i] = v.m_pData[i];
		}

		//
		virtual ~TFixedArray()
		{
			SafeArrayDelete(m_pData);
		}

		//
		void Clear()
		{
			SafeArrayDelete(m_pData);
			m_Length = 0;
		}

		//
		void DeleteAndClear()
		{
			for (int i = 0; i < m_Length; i++)
				delete m_pData[i];

			SafeArrayDelete(m_pData);
			m_Length = 0;
		}

		//
		void SetLength(int _Length)
		{
			Resize(_Length);
		}

		//
		void SetLength(int _Length,T _Value)
		{
			Resize(_Length);

			for (int i = 0; i < m_Length; i++)
				m_pData[i] = _Value;
		}

		//
		T& GetFirst()
		{
			return m_pData[0];
		}

		//
		const T& GetFirst() const
		{
			return m_pData[0];
		}

		//
		T& GetLast()
		{
			return m_pData[m_Length - 1];
		}

		//
		const T& GetLast() const
		{
			return m_pData[m_Length - 1];
		}

		//
		bool IsEmpty() const
		{
			return m_Length == 0;
		}

		//
		int GetLength() const
		{
			return m_Length;
		}

		//
		bool IsValidIndex(int Index) const
		{
			if (Index < 0 || Index >= m_Length)
				return false;

			return true;
		}

		//
		T* GetPointer()
		{
			return m_pData;
		}

		//
		const T* GetPointer() const
		{
			return m_pData;
		}

		//
		int Find(const T &e)
		{
			for (int i = 0; i < GetLength(); i++)
				if (m_pData[i] == e)
					return i;

			return -1;
		}

		//
		void operator =(const TFixedArray<T> &v)
		{
			Clear();

			m_Length = v.m_Length;

			if (m_Length)
				m_pData	= new T [m_Length];
			else
				m_pData = 0x0;

			for (int i = 0; i < m_Length; i++)
				m_pData[i] = v.m_pData[i];
		}

		//
		T& operator [](int i)
		{
#ifdef FOO_MODE_DEBUG
			if (!IsValidIndex(i))
				NFoo::DebugBreak();
#endif

			return m_pData[i];
		}

		//
		const T& operator [](int i) const
		{
#ifdef FOO_MODE_DEBUG
			if (!IsValidIndex(i))
				NFoo::DebugBreak();
#endif

			return m_pData[i];
		}

	private:
		void Resize(int NewLength)
		{
			Clear();

			if (NewLength > 0)
			{
				m_pData = new T [NewLength];
				m_Length = NewLength;
			}
		}

		int32	m_Length;
		T*		m_pData;
	};
}

#endif
