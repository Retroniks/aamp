// ----------------------------------------------------------------
// File: staticvector.h
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#ifndef _FRAMEWORK_STATICVECTOR_
#define _FRAMEWORK_STATICVECTOR_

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
			m_pData		= NULL;
			m_Length	= 0;
		}

		//
		explicit TStaticVector(int _Length)
		{
			m_pData		= NULL;
			m_Length	= 0;

			Resize(_Length);
		}

		//
		TStaticVector(const TStaticVector<T> &_V)
		{
			m_Length = _V.m_Length;

			if (m_Length)
				m_pData	= new T [m_Length];
			else
				m_pData = NULL;

			for (int i = 0; i < m_Length; i++)
				m_pData[i] = _V.m_pData[i];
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
		T& First()
		{
			return m_pData[0];
		}

		//
		const T& First() const
		{
			return m_pData[0];
		}

		//
		T& Last()
		{
			return m_pData[m_Length - 1];
		}

		//
		const T& Last() const
		{
			return m_pData[m_Length - 1];
		}

		//
		bool Empty() const
		{
			return m_Length == 0;
		}

		//
		int Length() const
		{
			return m_Length;
		}

		//
		bool IsValidIndex(int _Index) const
		{
			if (_Index < 0 || _Index >= Length())
				return false;

			return true;
		}

		//
		T* LinearAddress()
		{
			return m_pData;
		}

		//
		const T* LinearAddress() const
		{
			return m_pData;
		}

		//
		int Find(const T &_t)
		{
			for (int i = 0; i < Length(); i++)
				if (m_pData[i] == _t)
					return i;

			return -1;
		}

		//
		void operator =(const TStaticVector<T> &_V)
		{
			Clear();

			m_Length = _V.m_Length;

			if (m_Length)
				m_pData	= new T [m_Length];
			else
				m_pData = NULL;

			for (int i = 0; i < m_Length; i++)
				m_pData[i] = _V.m_pData[i];
		}

		//
		T& operator [](intr _Index)
		{
#ifdef FOO_MODE_DEBUG
			if (!IsValidIndex(_Index))
				NFoo::DebugBreak();
#endif

			return m_pData[_Index];
		}

		//
		const T& operator [](intr _Index) const
		{
#ifdef FOO_MODE_DEBUG
			if (!IsValidIndex(_Index))
				NFoo::DebugBreak();
#endif

			return m_pData[_Index];
		}

	private:
		//
		void Resize(int _NewLength)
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

			if (_NewLength > 0)
			{
				m_pData = new T [_NewLength];
				m_Length = _NewLength;
			}
		}

		int32	m_Length;
		T*		m_pData;
	};

}

#endif
