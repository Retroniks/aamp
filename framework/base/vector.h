// ----------------------------------------------------------------
// File: vector.h
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#ifndef FRAMEWORK_VECTOR
#define FRAMEWORK_VECTOR

#include "base.h"

namespace NFramework
{
	// Dynamic array
	template <typename T, int TMINSIZE = 16>
	class TVector
	{
	public:
		// ----------------------------------------------------------------
		// Name:		None
		// Description: None
		// ----------------------------------------------------------------
		TVector()
		{
			m_pData			= 0x0;
			m_NumElements	= 0;
			m_Capacity		= 0;
		}

		// ----------------------------------------------------------------
		// Name:		None
		// Description: None
		// ----------------------------------------------------------------
		TVector(const TVector<T> &v)
		{
			m_NumElements	= v.m_NumElements;
			m_Capacity		= v.m_Capacity;

			if (m_Capacity)
				m_pData	= new T [m_Capacity];
			else
				m_pData = 0x0;

			for (int i = 0; i < m_NumElements; i++)
				m_pData[i] = v.m_pData[i];
		}

		// ----------------------------------------------------------------
		// Name:		None
		// Description: None
		// ----------------------------------------------------------------
		TVector(const T &v)
		{
			m_pData			= 0x0;
			m_NumElements	= 0;
			m_Capacity		= 0;

			InsertLast(v);
		}

		// ----------------------------------------------------------------
		// Name:		None
		// Description: None
		// ----------------------------------------------------------------
		TVector(const T *pValues, int Length)
		{
			m_pData			= 0x0;
			m_NumElements	= 0;
			m_Capacity		= 0;

			InsertLast(pValues, Length);
		}

		// ----------------------------------------------------------------
		// Name:		None
		// Description: None
		// ----------------------------------------------------------------
		virtual ~TVector()
		{
			SafeArrayDelete(m_pData);
		}

		// ----------------------------------------------------------------
		// Name:		InsertByIndex
		// Description: None
		// ----------------------------------------------------------------
		void InsertByIndex(int Index, const T &Element)
		{
			Assert(Index >= 0 && Index <= GetLength());

			Resize(1);

			for (int i = m_NumElements - 2; i >= Index; i--)
				m_pData[i + 1] = m_pData[i];

			m_pData[Index] = Element;
		}

		// ----------------------------------------------------------------
		// Name:		InsertFirst
		// Description: None
		// ----------------------------------------------------------------
		void InsertFirst(const T &Element)
		{
			Resize(1);

			for (int i = m_NumElements - 2; i >= 0; i--)
				m_pData[i + 1] = m_pData[i];

			m_pData[0] = Element;
		}

		// ----------------------------------------------------------------
		// Name:		InsertLast
		// Description: None
		// ----------------------------------------------------------------
		void InsertLast(const T &Element)
		{
			Resize(1);

			m_pData[m_NumElements - 1] = Element;
		}

		// ----------------------------------------------------------------
		// Name:		InsertLast
		// Description: None
		// ----------------------------------------------------------------
		void InsertLast(const T *pElement, int Length)
		{
			Resize(Length);

			for (int i = 0; i < Length; i++)
				m_pData[m_NumElements + i - Length] = pElement[i];
		}

		// ----------------------------------------------------------------
		// Name:		InsertLast
		// Description: None
		// ----------------------------------------------------------------
		void InsertLast(const TVector &v)
		{
			InsertLast(v.GetPointer(), v.GetLength());
		}

		/*
		// ----------------------------------------------------------------
		// Name:		InsertUniqueLast
		// Description: None
		// ----------------------------------------------------------------
		int InsertUniqueLast(const T &Element)
		{
			for (int i = 0; i < m_NumElements; i++)
				if (Element == m_pData[i])
					return i;

			InsertLast(Element);

			return m_NumElements-1;
		}
		*/

		// ----------------------------------------------------------------
		// Name:		EraseByIndex
		// Description: None
		// ----------------------------------------------------------------
		bool EraseByIndex(int32 Index)
		{
#ifdef FOO_MODE_DEBUG
			Assert(IsValidIndex(Index));
#endif	

			if (m_NumElements == 0)
				return false;

			for (int i = Index; i < m_NumElements - 1; i++)
				m_pData[i] = m_pData[i + 1];

			Resize(-1);

			return true;
		}

		// ----------------------------------------------------------------
		// Name:		EraseElement
		// Description: None
		// ----------------------------------------------------------------
		bool EraseElement(const T &Elem)
		{
			for (int i = 0; i < m_NumElements; i++)
				if (m_pData[i] == Elem)
					return EraseByIndex(i);

			return false;
		}

		// ----------------------------------------------------------------
		// Name:		EraseFirst
		// Description: None
		// ----------------------------------------------------------------
		bool EraseFirst()
		{
			EraseByIndex(0);

			return true;
		}

		// ----------------------------------------------------------------
		// Name:		EraseLast
		// Description: None
		// ----------------------------------------------------------------
		bool EraseLast()
		{
			if (m_NumElements == 0)
				return false;

			Resize(-1);

			return true;
		}

		// ----------------------------------------------------------------
		// Name:		FreeMemory
		// Description: None
		// ----------------------------------------------------------------
		void FreeMemory()
		{
			m_Capacity = 0;
			m_NumElements = 0;
			SafeArrayDelete(m_pData);
		}

		// ----------------------------------------------------------------
		// Name:		Clear
		// Description: None
		// ----------------------------------------------------------------
		void Clear()
		{
			m_NumElements = 0;
		}

		// ----------------------------------------------------------------
		// Name:		DeleteAndClear
		// Description: None
		// ----------------------------------------------------------------
		void DeleteAndClear()
		{
			for (int i = 0; i < m_NumElements; i++)
				delete m_pData[i];

			m_NumElements = 0;
		}

		// ----------------------------------------------------------------
		// Name:		ArrayDeleteAndClear
		// Description: None
		// ----------------------------------------------------------------
		void ArrayDeleteAndClear()
		{
			for (int i = 0; i < m_NumElements; i++)
				delete [] m_pData[i];

			m_NumElements = 0;
		}

		// ----------------------------------------------------------------
		// Name:		OptimizeMemoryUse
		// Description: None
		// ----------------------------------------------------------------
		void OptimizeMemoryUse()
		{
			if (m_NumElements > 0)
			{
				if (m_Capacity > m_NumElements)
				{
					// Allocate memory for a new vector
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
				FreeMemory();
		}

		// ----------------------------------------------------------------
		// Name:		SetLength
		// Description: None
		// ----------------------------------------------------------------
		void SetLength(int Length)
		{
			Resize(Length - m_NumElements);
		}

		// ----------------------------------------------------------------
		// Name:		SetLength
		// Description: None
		// ----------------------------------------------------------------
		void SetLength(int Length, T InitialValue)
		{
			Clear();
			Resize(Length);

			for (int i = 0; i < m_NumElements; i++)
				m_pData[i] = InitialValue;
		}

		// ----------------------------------------------------------------
		// Name:		GetFirst
		// Description: None
		// ----------------------------------------------------------------
		T& GetFirst()
		{
			return m_pData[0];
		}

		// ----------------------------------------------------------------
		// Name:		GetFirst
		// Description: None
		// ----------------------------------------------------------------
		const T& GetFirst() const
		{
			return m_pData[0];
		}

		// ----------------------------------------------------------------
		// Name:		GetLast
		// Description: None
		// ----------------------------------------------------------------
		T& GetLast()
		{
			return m_pData[m_NumElements - 1];
		}

		// ----------------------------------------------------------------
		// Name:		GetLast
		// Description: None
		// ----------------------------------------------------------------
		const T& GetLast() const
		{
			return m_pData[m_NumElements - 1];
		}

		// ----------------------------------------------------------------
		// Name:		IsEmpty
		// Description: None
		// ----------------------------------------------------------------
		bool IsEmpty() const
		{
			return m_NumElements == 0;
		}

		// ----------------------------------------------------------------
		// Name:		HasElements
		// Description: None
		// ----------------------------------------------------------------
		bool HasElements() const
		{
			return m_NumElements > 0;
		}

		// ----------------------------------------------------------------
		// Name:		GetLength
		// Description: None
		// ----------------------------------------------------------------
		int GetLength() const
		{
			return m_NumElements;
		}

		// ----------------------------------------------------------------
		// Name:		IsValidIndex
		// Description: None
		// ----------------------------------------------------------------
		bool IsValidIndex(int Index) const
		{
			if (Index < 0 || Index >= m_NumElements)
				return false;

			return true;
		}

		// ----------------------------------------------------------------
		// Name:		GetPointer
		// Description: None
		// ----------------------------------------------------------------
		T* GetPointer()
		{
			return m_pData;
		}

		// ----------------------------------------------------------------
		// Name:		GetPointer
		// Description: None
		// ----------------------------------------------------------------
		const T* GetPointer() const
		{
			return m_pData;
		}

		// ----------------------------------------------------------------
		// Name:		Find
		// Description: None
		// ----------------------------------------------------------------
		int Find(const T &v)
		{
			for (int i = 0; i < GetLength(); i++)
				if (m_pData[i] == v)
					return i;

			return -1;
		}

		// ----------------------------------------------------------------
		// Name:		operator =
		// Description: None
		// ----------------------------------------------------------------
		void operator = (const TVector<T> &v)
		{
			Clear();

			m_NumElements	= v.m_NumElements;
			m_Capacity		= v.m_Capacity;

			if (m_Capacity)
				m_pData	= new T [m_Capacity];
			else
				m_pData = 0x0;

			for (int i = 0; i < m_NumElements; i++)
				m_pData[i] = v.m_pData[i];
		}

		// ----------------------------------------------------------------
		// Name:		operator []
		// Description: None
		// ----------------------------------------------------------------
		T& operator [] (int i)
		{
			Assert(IsValidIndex(i));

			return m_pData[i];
		}

		// ----------------------------------------------------------------
		// Name:		operator []
		// Description: None
		// ----------------------------------------------------------------
		const T& operator [] (int i) const
		{
			Assert(IsValidIndex(i));

			return m_pData[i];
		}

		// ----------------------------------------------------------------
		// Name:		Resize
		// Description: None
		// ----------------------------------------------------------------
		void Resize(int DeltaSize)
		{
			int NewElementCount = m_NumElements + DeltaSize;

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
			//else if (DeltaSize < 0)
			//{
			//	int32 NewCapacity = CapacityFunc(NewElementCount);

			//	if (NewCapacity != m_Capacity)
			//	{
			//		m_Capacity = NewCapacity;

			//		// Allocate memory for a new TVector
			//		T *pTempVector = new T [m_Capacity];

			//		// Copy
			//		for (int i = 0; i < NewElementCount; i++)
			//			pTempVector[i] = m_pData[i];

			//		delete [] m_pData;
			//		m_pData = pTempVector;
			//	}

			//}

			m_NumElements = NewElementCount;
		}

	private:
		inline int CapacityFunc(int n)
		{
			// Round n to the smallest power-of-2 that is greater than n
			n--; n |= n >> 1; n |= n >> 2; n |= n >> 4; n |= n >> 8; n |= n >> 16; n++;

			return Max(TMINSIZE, n);
		}

		int32	m_NumElements;
		int32	m_Capacity;
		T*		m_pData;
	};
}

#endif
