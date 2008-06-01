// ----------------------------------------------------------------
// File: array.h
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#ifndef FRAMEWORK_ARRAY
#define FRAMEWORK_ARRAY

#include "base.h"

namespace NFramework
{
	// Dynamic array
	template <typename T>
	class TArray
	{
	public:
		// ----------------------------------------------------------------
		// Name:		None
		// Description: None
		// ----------------------------------------------------------------
		TArray()
		{
			m_pData			= 0x0;
			m_NumElements	= 0;
			m_Capacity		= 0;
		}

		// ----------------------------------------------------------------
		// Name:		None
		// Description: None
		// ----------------------------------------------------------------
		TArray(const TArray<T> &v)
		{
			m_Capacity		= v.m_NumElements;
			m_NumElements	= v.m_NumElements;

			if (m_Capacity > 0)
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
		TArray(const T &v)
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
		TArray(const T *pValues, int Length)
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
		virtual ~TArray()
		{
			SafeArrayDelete(m_pData);
		}

		// ----------------------------------------------------------------
		// Name:		InsertByIndex
		// Description: None
		// ----------------------------------------------------------------
		void InsertByIndex(int Index, const T &Element)
		{
			AddElements(1);

			for (int i = m_NumElements - 2; i >= Index; i--)
				m_pData[i + 1] = m_pData[i];

			Assert(IsValidIndex(Index));
			m_pData[Index] = Element;
		}

		// ----------------------------------------------------------------
		// Name:		InsertFirst
		// Description: None
		// ----------------------------------------------------------------
		void InsertFirst(const T &Element)
		{
			AddElements(1);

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
			AddElements(1);

			m_pData[m_NumElements - 1] = Element;
		}

		// ----------------------------------------------------------------
		// Name:		InsertLast
		// Description: None
		// ----------------------------------------------------------------
		void InsertLast(const T *pElement, int Length)
		{
			AddElements(Length);

			for (int i = 0; i < Length; i++)
				m_pData[m_NumElements + i - Length] = pElement[i];
		}

		// ----------------------------------------------------------------
		// Name:		InsertLast
		// Description: None
		// ----------------------------------------------------------------
		void InsertLast(const TArray &v)
		{
			InsertLast(v.GetPointer(), v.GetLength());
		}

		// ----------------------------------------------------------------
		// Name:		EraseByIndex
		// Description: None
		// ----------------------------------------------------------------
		bool EraseByIndex(int32 Index)
		{
			Assert(IsValidIndex(Index));
			Assert(m_NumElements > 0);

			for (int i = Index; i < m_NumElements - 1; i++)
				m_pData[i] = m_pData[i + 1];

			RemoveElements(1);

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

			RemoveElements(1);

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
			SetSize(Length);
		}

		// ----------------------------------------------------------------
		// Name:		SetSize
		// Description: None
		// ----------------------------------------------------------------
		void SetSize(int Size)
		{
			if (Size > m_NumElements)
				AddElements(Size - m_NumElements);
		}

		// ----------------------------------------------------------------
		// Name:		Reserve
		// Description: None
		// ----------------------------------------------------------------
		void Reserve(int Size)
		{
			Allocate(Size);
		}

		// ----------------------------------------------------------------
		// Name:		GetFirst
		// Description: None
		// ----------------------------------------------------------------
		T& GetFirst()
		{
			Assert(m_NumElements > 0);
			return m_pData[0];
		}

		// ----------------------------------------------------------------
		// Name:		GetFirst
		// Description: None
		// ----------------------------------------------------------------
		const T& GetFirst() const
		{
			Assert(m_NumElements > 0);
			return m_pData[0];
		}

		// ----------------------------------------------------------------
		// Name:		GetLast
		// Description: None
		// ----------------------------------------------------------------
		T& GetLast()
		{
			Assert(m_NumElements > 0);
			return m_pData[m_NumElements - 1];
		}

		// ----------------------------------------------------------------
		// Name:		GetLast
		// Description: None
		// ----------------------------------------------------------------
		const T& GetLast() const
		{
			Assert(m_NumElements > 0);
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
		// Name:		GetSize
		// Description: None
		// ----------------------------------------------------------------
		int GetSize() const
		{
			return m_NumElements;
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
			return Index >= 0 && Index < m_NumElements;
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
		void operator = (const TArray<T> &v)
		{
			FreeMemory();

			m_Capacity		= v.m_NumElements;
			m_NumElements	= v.m_NumElements;

			if (m_Capacity > 0)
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

	private:
		// ----------------------------------------------------------------
		// Name:		AddElements(
		// Description: None
		// ----------------------------------------------------------------
		void AddElements(int DeltaSize)
		{
			Assert(DeltaSize >= 0);

			int NewNumElements = m_NumElements + DeltaSize;

			if (NewNumElements > m_Capacity)
			{
				int NewCapacity = CapacityFunc(NewNumElements);
				Allocate(NewCapacity);
			}

			m_NumElements = NewNumElements;
		}

		// ----------------------------------------------------------------
		// Name:		RemoveElements
		// Description: None
		// ----------------------------------------------------------------
		void RemoveElements(int DeltaSize)
		{
			Assert(DeltaSize >= 0);

			m_NumElements -= DeltaSize;

			if (m_NumElements <= 0)
				Clear();
		}

		// ----------------------------------------------------------------
		// Name:		Allocate
		// Description: None
		// ----------------------------------------------------------------
		void Allocate(int Size)
		{
			if (m_Capacity >= Size)
				return;

			m_Capacity = Size;

			if (m_pData)
			{
				// Allocate memory and copy
				T *pTempVector = new T [m_Capacity];

				for (int i = 0; i < m_NumElements; i++)
					pTempVector[i] = m_pData[i];

				delete [] m_pData;
				m_pData = pTempVector;
			}
			else
				m_pData = new T [m_Capacity];
		}

		// ----------------------------------------------------------------
		// Name:		CapacityFunc
		// Description: None
		// ----------------------------------------------------------------
		inline int CapacityFunc(int n)
		{	
			const int MinSize = 1 << 3;

			// Round n to the smallest power-of-2 that is greater than n
			n--; n |= n >> 1; n |= n >> 2; n |= n >> 4; n |= n >> 8; n |= n >> 16; n++;

			return Max(MinSize, n);
		}

	private:
		int32	m_NumElements;
		int32	m_Capacity;
		T*		m_pData;
	};
}

#endif
