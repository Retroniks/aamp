// ----------------------------------------------------------------
// File: staticvector.h
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#ifndef FRAMEWORK_STATICVECTOR
#define FRAMEWORK_STATICVECTOR

#include <foo/base/base.h>

namespace NFramework
{

	//
	// Static Array/Vector
	//
	template <typename T>
	class TStaticVector
	{
	public:
		//
		TStaticVector()
		{
			m_pData		= 0x0;
			m_Length	= 0;
		}

		//
		explicit TStaticVector(int Length)
		{
			m_pData		= 0x0;
			m_Length	= 0;

			Resize(Length);
		}

		//
		TStaticVector(const TStaticVector<T> &v)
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
		virtual ~TStaticVector()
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
		void operator =(const TStaticVector<T> &v)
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
		T& operator [](intr i)
		{
#ifdef FOO_MODE_DEBUG
			if (!IsValidIndex(i))
				NFoo::DebugBreak();
#endif

			return m_pData[i];
		}

		//
		const T& operator [](intr i) const
		{
#ifdef FOO_MODE_DEBUG
			if (!IsValidIndex(i))
				NFoo::DebugBreak();
#endif

			return m_pData[i];
		}

	private:
		//
		void Resize(int NewLength)
		{
			/*
			if (_NewLength <= 0)
			{
				Clear();
			}
			else if (_NewLength != m_Length)
			{
				T *pTempBuffer = new T [_NewLength];

				int ToCopy = (_NewLength < m_Length ? _NewLength : m_Length);

				for (int i = 0; i < ToCopy; i++)
					pTempBuffer[i] = m_pData[i];

				SafeArrayDelete(m_pData);
				m_pData = pTempBuffer;
				m_Length = _NewLength;
			}
			*/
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
