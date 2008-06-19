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
			m_pData	= 0x0;
			m_Size	= 0;
		}

		//
		explicit TFixedArray(int Size)
		{
			m_pData	= 0x0;
			m_Size	= 0;

			Resize(Size);
		}

		//
		TFixedArray(const TFixedArray<T> &v)
		{
			m_Size = v.m_Size;

			if (m_Size)
				m_pData	= new T [m_Size];
			else
				m_pData = 0x0;

			for (int i = 0; i < m_Size; i++)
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
			m_Size = 0;
		}

		//
		void DeleteAndClear()
		{
			for (int i = 0; i < m_Size; i++)
				delete m_pData[i];

			SafeArrayDelete(m_pData);
			m_Size = 0;
		}

		//
		void SetSize(int _Size)
		{
			Resize(_Size);
		}

		//
		void SetSize(int _Size, T _Value)
		{
			Resize(_Size);

			for (int i = 0; i < m_Size; i++)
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
			return m_pData[m_Size - 1];
		}

		//
		const T& GetLast() const
		{
			return m_pData[m_Size - 1];
		}

		//
		bool IsEmpty() const
		{
			return m_Size == 0;
		}

		//
		int GetSize() const
		{
			return m_Size;
		}

		//
		bool IsValidIndex(int Index) const
		{
			if (Index < 0 || Index >= m_Size)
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
			for (int i = 0; i < GetSize(); i++)
				if (m_pData[i] == e)
					return i;

			return -1;
		}

		//
		void operator =(const TFixedArray<T> &v)
		{
			Clear();

			m_Size = v.m_Size;

			if (m_Size)
				m_pData	= new T [m_Size];
			else
				m_pData = 0x0;

			for (int i = 0; i < m_Size; i++)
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
		void Resize(int NewSize)
		{
			Clear();

			if (NewSize > 0)
			{
				m_pData = new T [NewSize];
				m_Size = NewSize;
			}
		}

		int32	m_Size;
		T*		m_pData;
	};
}

#endif
