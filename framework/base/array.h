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
	// Dynamic resizable array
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
			m_Size		= 0;
			m_Capacity	= 0;
			m_pData		= 0x0;
		}

		// ----------------------------------------------------------------
		// Name:		None
		// Description: None
		// ----------------------------------------------------------------
		TArray(const TArray<T> &v)
		{
			m_Size = v.m_Size;
			m_Capacity = v.m_Size;

			if (m_Capacity > 0)
				m_pData	= new T [m_Capacity];
			else
				m_pData = 0x0;

			for (int i = 0; i < m_Size; i++)
				m_pData[i] = v.m_pData[i];
		}

		// ----------------------------------------------------------------
		// Name:		None
		// Description: None
		// ----------------------------------------------------------------
		TArray(const T &v)
		{
			m_Size		= 0;
			m_Capacity	= 0;
			m_pData		= 0x0;

			InsertLast(v);
		}

		// ----------------------------------------------------------------
		// Name:		None
		// Description: None
		// ----------------------------------------------------------------
		TArray(const T *pValues, int Length)
		{
			m_Size		= 0;
			m_Capacity	= 0;
			m_pData		= 0x0;

			InsertLast(pValues, Length);
		}

		// ----------------------------------------------------------------
		// Name:		None
		// Description: None
		// ----------------------------------------------------------------
		virtual ~TArray()
		{
			FreeMemory();
		}

		// ----------------------------------------------------------------
		// Name:		Insert
		// Description: None
		// ----------------------------------------------------------------
		void Insert(int Index, const T &Element)
		{
			InternalExpand(1);

			Assert(IsValidIndex(Index));

			for (int i = m_Size - 2; i >= Index; i--)
				m_pData[i + 1] = m_pData[i];

			m_pData[Index] = Element;
		}

		// ----------------------------------------------------------------
		// Name:		InsertFirst
		// Description: None
		// ----------------------------------------------------------------
		void InsertFirst(const T &Element)
		{
			InternalExpand(1);

			for (int i = m_Size - 2; i >= 0; i--)
				m_pData[i + 1] = m_pData[i];

			m_pData[0] = Element;
		}

		// ----------------------------------------------------------------
		// Name:		InsertLast
		// Description: None
		// ----------------------------------------------------------------
		void InsertLast(const T &Element)
		{
			InternalExpand(1);
			m_pData[m_Size - 1] = Element;
		}

		// ----------------------------------------------------------------
		// Name:		InsertLast
		// Description: None
		// ----------------------------------------------------------------
		void InsertLast(const T *pElement, int Length)
		{
			InternalExpand(Length);

			for (int i = 0; i < Length; i++)
				m_pData[m_Size + i - Length] = pElement[i];
		}

		// ----------------------------------------------------------------
		// Name:		InsertLast
		// Description: None
		// ----------------------------------------------------------------
		void InsertLast(const TArray<T> &v)
		{
			InsertLast(v.GetPointer(), v.GetSize());
		}

		// ----------------------------------------------------------------
		// Name:		Erase
		// Description: None
		// ----------------------------------------------------------------
		void Erase(int32 Index)
		{
			Assert(IsValidIndex(Index));
			Destruct(Index);

			for (int i = Index; i < m_Size - 1; i++)
				m_pData[i] = m_pData[i + 1];

			InternalShrink(1);
		}

		// ----------------------------------------------------------------
		// Name:		EraseSwap
		// Description: O(1) erase. Does not preserve order!
		// ----------------------------------------------------------------
		void EraseSwap(int32 Index)
		{
			Assert(IsValidIndex(Index));
			Destruct(Index);

			m_pData[Index] = m_pData[m_Size-1];

			InternalShrink(1);
		}

		// ----------------------------------------------------------------
		// Name:		EraseElement
		// Description: None
		// ----------------------------------------------------------------
		bool EraseElement(const T &Elem)
		{
			for (int i = 0; i < m_Size; i++)
				if (m_pData[i] == Elem)
				{
					Erase(i);
					return true;
				}

			return false;
		}

		// ----------------------------------------------------------------
		// Name:		EraseFirst
		// Description: None
		// ----------------------------------------------------------------
		void EraseFirst()
		{
			Erase(0);
		}

		// ----------------------------------------------------------------
		// Name:		EraseLast
		// Description: None
		// ----------------------------------------------------------------
		void EraseLast()
		{
			Assert(m_Size > 0);
			Destruct(m_Size-1);
			InternalShrink(1);
		}

		// ----------------------------------------------------------------
		// Name:		Clear
		// Description: None
		// ----------------------------------------------------------------
		void Clear()
		{
			Destruct(0, m_Size);
			m_Size = 0;
		}

		// ----------------------------------------------------------------
		// Name:		FreeMemory
		// Description: None
		// ----------------------------------------------------------------
		void FreeMemory()
		{
			Clear();
			SafeArrayDelete(m_pData);
			m_Capacity = 0;
		}

		// ----------------------------------------------------------------
		// Name:		Apply
		// Description: None
		// ----------------------------------------------------------------
		void Apply(void(*f)(T&))
		{
			for (int i = 0; i < m_Size; i++)
				f(m_pData[i]);
		}

		// ----------------------------------------------------------------
		// Name:		DeleteClear
		// Description: None
		// ----------------------------------------------------------------
		void DeleteClear()
		{
			for (int i = 0; i < m_Size; i++)
				delete m_pData[i];

			Clear();
		}

		// ----------------------------------------------------------------
		// Name:		ArrayDeleteClear
		// Description: None
		// ----------------------------------------------------------------
		void ArrayDeleteClear()
		{
			for (int i = 0; i < m_Size; i++)
				delete [] m_pData[i];

			Clear();
		}

		// ----------------------------------------------------------------
		// Name:		OptimizeMemoryUse
		// Description: None
		// ----------------------------------------------------------------
		void OptimizeMemoryUse()
		{
			if (m_Size > 0)
			{
				if (m_Capacity > m_Size)
				{
					// InternalAllocate memory for a new vector
					T *pTempVector = new T [m_Size];

					// Copy
					for (int i = 0; i < m_Size; i++)
						pTempVector[i] = m_pData[i];

					delete [] m_pData;
					m_pData = pTempVector;
					m_Capacity = m_Size;
				}
			}
			else
				FreeMemory();
		}

		// ----------------------------------------------------------------
		// Name:		SetSize
		// Description: None
		// ----------------------------------------------------------------
		void SetSize(int Size)
		{
			Assert(Size >= 0);

			if (Size > m_Size)
				Expand(Size - m_Size);
			else if (Size < m_Size)
				Shrink(m_Size - Size);
		}

		// ----------------------------------------------------------------
		// Name:		Expand
		// Description: None
		// ----------------------------------------------------------------
		void Expand(int Size)
		{
			Assert(Size > 0);
			InternalExpand(Size);
		}

		// ----------------------------------------------------------------
		// Name:		Shrink
		// Description: None
		// ----------------------------------------------------------------
		void Shrink(int Size)
		{
			Assert(Size > 0);
			Destruct(m_Size - Size, m_Size);
			InternalShrink(Size);
		}

		// ----------------------------------------------------------------
		// Name:		Reserve
		// Description: None
		// ----------------------------------------------------------------
		void Reserve(int Size)
		{
			InternalAllocate(Size);
		}

		// ----------------------------------------------------------------
		// Name:		GetFirst
		// Description: None
		// ----------------------------------------------------------------
		T& GetFirst()
		{
			Assert(m_Size > 0);
			return m_pData[0];
		}

		// ----------------------------------------------------------------
		// Name:		GetFirst
		// Description: None
		// ----------------------------------------------------------------
		const T& GetFirst() const
		{
			Assert(m_Size > 0);
			return m_pData[0];
		}

		// ----------------------------------------------------------------
		// Name:		GetLast
		// Description: None
		// ----------------------------------------------------------------
		T& GetLast()
		{
			Assert(m_Size > 0);
			return m_pData[m_Size - 1];
		}

		// ----------------------------------------------------------------
		// Name:		GetLast
		// Description: None
		// ----------------------------------------------------------------
		const T& GetLast() const
		{
			Assert(m_Size > 0);
			return m_pData[m_Size - 1];
		}

		// ----------------------------------------------------------------
		// Name:		IsEmpty
		// Description: None
		// ----------------------------------------------------------------
		bool IsEmpty() const
		{
			return m_Size == 0;
		}

		// ----------------------------------------------------------------
		// Name:		HasElements
		// Description: None
		// ----------------------------------------------------------------
		bool HasElements() const
		{
			return m_Size > 0;
		}

		// ----------------------------------------------------------------
		// Name:		GetSize
		// Description: None
		// ----------------------------------------------------------------
		int GetSize() const
		{
			return m_Size;
		}

		// ----------------------------------------------------------------
		// Name:		IsValidIndex
		// Description: None
		// ----------------------------------------------------------------
		bool IsValidIndex(int Index) const
		{
			return Index >= 0 && Index < m_Size;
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
			for (int i = 0; i < GetSize(); i++)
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

			m_Capacity		= v.m_Size;
			m_Size	= v.m_Size;

			if (m_Capacity > 0)
				m_pData	= new T [m_Capacity];
			else
				m_pData = 0x0;

			for (int i = 0; i < m_Size; i++)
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
		// Name:		InternalExpand
		// Description: None
		// ----------------------------------------------------------------
		void InternalExpand(int Size)
		{
			Assert(Size >= 0);

			int NewNumElements = m_Size + Size;

			if (NewNumElements > m_Capacity)
			{
				int NewCapacity = CapacityFunc(NewNumElements);
				InternalAllocate(NewCapacity);
			}

			m_Size = NewNumElements;
		}

		// ----------------------------------------------------------------
		// Name:		InternalShrink
		// Description: None
		// ----------------------------------------------------------------
		void InternalShrink(int Size)
		{
			Assert(Size >= 0);

			m_Size -= Size;

			if (m_Size <= 0)
				m_Size = 0;
		}

		// ----------------------------------------------------------------
		// Name:		InternalAllocate
		// Description: None
		// ----------------------------------------------------------------
		void InternalAllocate(int Size)
		{
			if (m_Capacity >= Size)
				return;

			m_Capacity = Size;

			if (m_pData)
			{
				// InternalAllocate memory and copy
				T *pTempVector = new T [m_Capacity];

				for (int i = 0; i < m_Size; i++)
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

		// ----------------------------------------------------------------
		// Name:		Destruct
		// Description: None
		// ----------------------------------------------------------------
		inline void Destruct(int Index)
		{	
			m_pData[Index].~T();
		}

		// ----------------------------------------------------------------
		// Name:		Destruct
		// Description: None
		// ----------------------------------------------------------------
		inline void Destruct(int Start, int End)
		{	
			for (int i = Start; i < End; i++)
				m_pData[i].~T();
		}

	private:
		int32	m_Size;
		int32	m_Capacity;
		T*		m_pData;
	};
}

#endif
