// ----------------------------------------------------------------
// File: vector.h
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#ifndef _FRAMEWORK_VECTOR_
#define _FRAMEWORK_VECTOR_

#include <foo/base/math.h>

namespace NFramework
{

	//
	// Dynamic Array/Vector
	//
	template <typename T,int TMINSIZE = 8>
	class TVector
	{
	public:
		//
		TVector()
		{
			m_pData			= 0x0;
			m_NumElements	= 0;
			m_Capacity		= 0;
		}

		//
		TVector(const TVector<T> &_V)
		{
			m_NumElements	= _V.m_NumElements;
			m_Capacity		= _V.m_Capacity;

			if (m_Capacity)
				m_pData	= new T [m_Capacity];
			else
				m_pData = 0x0;

			for (int i = 0; i < m_NumElements; i++)
				m_pData[i] = _V.m_pData[i];
		}

		//
		TVector(const T &_Value)
		{
			m_pData			= 0x0;
			m_NumElements	= 0;
			m_Capacity		= 0;

			InsertLast(_Value);
		}

		//
		TVector(const T *_pValues, int _Length)
		{
			m_pData			= 0x0;
			m_NumElements	= 0;
			m_Capacity		= 0;

			InsertLast(_pValues,_Length);
		}

		//
		virtual ~TVector()
		{
			SafeArrayDelete(m_pData);
		}

		//
		void InsertByIndex(int _Index, const T &_Element)
		{
			Assert(_Index >= 0 && _Index <= Length());

			Resize(1);

			for (int i = m_NumElements - 2; i >= _Index; i--)
				m_pData[i + 1] = m_pData[i];

			m_pData[_Index] = _Element;
		}

		//
		void InsertFirst(const T &_Element)
		{
			Resize(1);

			for (int i = m_NumElements - 2; i >= 0; i--)
				m_pData[i + 1] = m_pData[i];

			m_pData[0] = _Element;
		}

		//
		void InsertLast(const T &_Element)
		{
			Resize(1);

			m_pData[m_NumElements - 1] = _Element;
		}

		//
		void InsertLast(const T *_pElement,int _Length)
		{
			Resize(_Length);

			for (int i = 0; i < _Length; i++)
				m_pData[m_NumElements + i - _Length] = _pElement[i];
		}

		//
		void InsertLast(const TVector &_Vector)
		{
			InsertLast(_Vector.LinearAddress(), _Vector.Length());
		}

		//
		void InsertSorted(const T &_Element)
		{
			Resize(1);

			for (int i = 0; i < m_NumElements - 1; i++)
				if (_Element > m_pData[i])
				{
					for (int j = m_NumElements - 2; j >= i; j--)
						m_pData[j + 1] = m_pData[j];

					m_pData[i] = _Element;

					return;
				}

			m_pData[m_NumElements - 1] = _Element;
		}

		//
		bool InsertUniqueLast(const T &_Element)
		{
			for (int i = 0; i < m_NumElements; i++)
				if (_Element == m_pData[i])
					return false;

			InsertLast(_Element);

			return true;
		}

		//
		bool EraseByIndex(int32 _Index)
		{
			if (m_NumElements == 0)
				return false;

			for (int i = _Index; i < m_NumElements - 1; i++)
				m_pData[i] = m_pData[i + 1];

			Resize(-1);

			return true;
		}

		//
		bool EraseElement(const T &_Elem)
		{
			for (int i = 0; i < m_NumElements; i++)
				if (m_pData[i] == _Elem)
					return EraseByIndex(i);

			return false;
		}

		//
		bool EraseFirst()
		{
			EraseByIndex(0);

			return true;
		}
		//
		bool EraseLast()
		{
			if (m_NumElements == 0)
				return false;

			Resize(-1);

			return true;
		}

		//
		void Clear()
		{
			SafeArrayDelete(m_pData);
			m_NumElements	= 0;
			m_Capacity		= 0;
		}

		//
		void DeleteAndClear()
		{
			for (int i = 0; i < m_NumElements; i++)
				delete m_pData[i];

			SafeArrayDelete(m_pData);
			m_NumElements	= 0;
			m_Capacity		= 0;
		}

		//
		void ArrayDeleteAndClear()
		{
			for (int i = 0; i < m_NumElements; i++)
				delete [] m_pData[i];

			SafeArrayDelete(m_pData);
			m_NumElements	= 0;
			m_Capacity		= 0;
		}

		//
		void Optimize()
		{
			if (m_NumElements > 0)
			{
				if (m_Capacity > m_NumElements)
				{
					// Allocate memory for a new TVector
					T *pTempVector = new T [m_NumElements];

					// Copy
					for (int i = 0; i < m_NumElements; i++)
						pTempVector[i] = m_pData[i];

					delete [] m_pData;
					m_pData = pTempVector;
					m_Capacity = m_NumElements;
				}
			}
			else
				Clear();
		}

		//
		void SetLength(int _Length)
		{
			Resize(_Length - m_NumElements);
		}

		//
		void SetLength(int _Length,T _Value)
		{
			Clear();
			Resize(_Length);

			for (int i = 0; i < m_NumElements; i++)
				m_pData[i] = _Value;
		}

		//
		void Increase()
		{
			Resize(1);
		}

		//
		void Decrease()
		{
			Resize(-1);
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
			return m_pData[m_NumElements - 1];
		}

		//
		const T& Last() const
		{
			return m_pData[m_NumElements - 1];
		}

		//
		bool Empty() const
		{
			return m_NumElements == 0;
		}

		//
		int Length() const
		{
			return m_NumElements;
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
		void operator =(const TVector<T> &_V)
		{
			Clear();

			m_NumElements	= _V.m_NumElements;
			m_Capacity		= _V.m_Capacity;

			if (m_Capacity)
				m_pData	= new T [m_Capacity];
			else
				m_pData = 0x0;

			for (int i = 0; i < m_NumElements; i++)
				m_pData[i] = _V.m_pData[i];
		}

		//
		T& operator [](intr _Index)
		{
#ifdef FOO_MODE_DEBUG
			Assert(IsValidIndex(_Index));
#endif

			return m_pData[_Index];
		}

		//
		const T& operator [](intr _Index) const
		{
#ifdef FOO_MODE_DEBUG
			if (_Index < 0 || _Index >= Length())
				NFoo::DebugBreak();
#endif

			return m_pData[_Index];
		}

	protected:
		//
		void Resize(intr _DeltaSize)
		{
			int NewElementCount = m_NumElements + _DeltaSize;

			if (NewElementCount <= 0)
			{
				Clear();
				return;
			}

			// Increase size
			if (NewElementCount > m_Capacity)
			{
				m_Capacity = CapacityFunc(NewElementCount);

				if (m_pData)
				{
					// Allocate memory for a new TVector
					T *pTempVector = new T [m_Capacity];

					// Copy
					for (int i = 0; i < m_NumElements; i++)
						pTempVector[i] = m_pData[i];

					delete [] m_pData;
					m_pData = pTempVector;
				}
				else
					m_pData = new T [m_Capacity];					
			}
			// Decrease size
			else if (_DeltaSize < 0)
			{
				int32 NewCapacity = CapacityFunc(NewElementCount);

				if (NewCapacity != m_Capacity)
				{
					m_Capacity = NewCapacity;

					// Allocate memory for a new TVector
					T *pTempVector = new T [m_Capacity];

					// Copy
					for (int i = 0; i < NewElementCount; i++)
						pTempVector[i] = m_pData[i];

					delete [] m_pData;
					m_pData = pTempVector;
				}

			}

			m_NumElements = NewElementCount;
		}

	private:
		inline int CapacityFunc(int _NumElements)
		{
			if (_NumElements > 0)
			{
				int s = _NumElements;

				// Round s to nearest power-of-2. You gotta love this code!
				s--;
				s |= s >> 1;
				s |= s >> 2;
				s |= s >> 4;
				s |= s >> 8;
				s |= s >> 16;
				s++;

				return Max(TMINSIZE, s);
			}

			return 0;

			/*
			int Size = (_NumElements > 0 ? (1 << (int)NFoo::ceil(NFoo::log(_NumElements) / NFoo::log(2))) : 0); // FIXME: slow
			int Size = (_NumElements > 0 ? (1 << int32(NFoo::ceil(NFoo::log((fp32)_NumElements) * 1.442695040888963f))) : 0);

			return (Size < TMINSIZE) ? TMINSIZE : Size;
			*/
		}

		int32	m_NumElements;
		int32	m_Capacity;
		T*		m_pData;
	};

}

#endif
