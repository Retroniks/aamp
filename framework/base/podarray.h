// ----------------------------------------------------------------
// File: podarray.h
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#ifndef FRAMEWORK_PODARRAY
#define FRAMEWORK_PODARRAY

#include "base.h"
#include "libc.h"
#include "functor.h"

namespace NFramework
{
	template <typename T>
	class TPodArray
	{
	public:
		// Creates a zero length array
		TPodArray();
		// Creates a copy of another array
		TPodArray(const TPodArray<T> &v);
		// Creates an array from a pointer and a length
		TPodArray(const T *pValues, int Length);
		// Deallocates array memory
		virtual ~TPodArray();

		// Insert an element at the specified index
		void InsertAt(int Index, const T &Element);
		// Insert at the end of the array
		void PushBack(const T &Element);
		// Insert another array the end of the array
		void Concat(const T *pElements, int Length);
		// Insert another array the end of the array
		void Concat(const TPodArray<T> &v);

		// Removes the element at the specified index
		void RemoveAt(int32 Index);
		// Removes the element at the specified index by swapping with the last element and decrementing size. This is fast but does not preserve order
		void RemoveAtSwap(int32 Index);
		// Remove the specified element by doing a linear search
		bool Remove(const T &Elem);
		// Removes the last element
		void PopBack();

		// Clear the array but don't deallocate memory
		void Clear();
		// Clear the array and deallocate memory
		void ClearAndDeallocate();

		// Find the specified elemeny using linear search
		int Find(const T &v);
		// Apply a functor to each element
		void ApplyFunctor(TFunctor1<T&> &);
		// Tries to reduce the capacity to avoid wasting storage
		void OptimizeCapacity();

		// Set the size of the array
		void SetSize(int Size);
		// Increment the size of the array
		void Expand(int Size);
		// Decrement the size of the array
		void Shrink(int Size);
		// Ensures no reallocation occurs for any size less than the specified
		void Reserve(int Size);

		// Returns a reference to the i'th element
		T& operator [] (int i);
		// Returns a const reference to the i'th element
		const T& operator [] (int i) const;
		// Make a copy of another array
		void operator = (const TPodArray<T> &);
		// Compares this array with the other array
		bool operator == (const TPodArray<T> &);

		T&			GetFirst();
		T&			GetLast();
		const T&	GetFirst()				const;
		const T&	GetLast()				const;

		T*			GetPointer()					{ return m_pData; }
		const T*	GetPointer()			const	{ return m_pData; }
		int			GetSize()				const	{ return m_Size; }
		bool		IsEmpty()				const	{ return m_Size == 0; }
		bool		IsNotEmpty()			const	{ return m_Size > 0; }
		bool		IsValidIndex(int Index) const	{ return Index >= 0 && Index < m_Size; }

	private:
		void 		InternalExpand(int Size);
		void 		InternalShrink(int Size);
		void 		InternalAllocate(int Size);

		inline int	GetNewCapacity(int Size);

	private:
		int32	m_Size;
		int32	m_Capacity;
		T*		m_pData;
	};

	// ----------------------------------------------------------------
	// Name:		None
	// Description: None
	// ----------------------------------------------------------------
	template <typename T>
	TPodArray<T>::TPodArray()
	{
		m_Size		= 0;
		m_Capacity	= 0;
		m_pData		= 0x0;
	}

	// ----------------------------------------------------------------
	// Name:		None
	// Description: None
	// ----------------------------------------------------------------
	template <typename T>
	TPodArray<T>::TPodArray(const TPodArray<T> &v)
	{
		m_Size = v.m_Size;
		m_Capacity = v.m_Size;

		if (m_Capacity > 0)
		{
			m_pData	= new T [m_Capacity];
			MemCopy(m_pData, v.m_pData, m_Size * sizeof(T));
		}
		else
			m_pData = 0x0;
	}

	// ----------------------------------------------------------------
	// Name:		None
	// Description: None
	// ----------------------------------------------------------------
	template <typename T>
	TPodArray<T>::TPodArray(const T *pValues, int Length)
	{
		m_Size		= 0;
		m_Capacity	= 0;
		m_pData		= 0x0;

		Concat(pValues, Length);
	}

	// ----------------------------------------------------------------
	// Name:		None
	// Description: None
	// ----------------------------------------------------------------
	template <typename T>
	TPodArray<T>::~TPodArray()
	{
		ClearAndDeallocate();
	}

	// ----------------------------------------------------------------
	// Name:		InsertAt
	// Description: None
	// ----------------------------------------------------------------
	template <typename T>
	void TPodArray<T>::InsertAt(int Index, const T &Element)
	{
		InternalExpand(1);

		Assert(IsValidIndex(Index));

		for (int i = m_Size - 2; i >= Index; i--)
			m_pData[i + 1] = m_pData[i];

		m_pData[Index] = Element;
	}

	// ----------------------------------------------------------------
	// Name:		PushBack
	// Description: None
	// ----------------------------------------------------------------
	template <typename T>
	void TPodArray<T>::PushBack(const T &Element)
	{
		InternalExpand(1);
		m_pData[m_Size - 1] = Element;
	}

	// ----------------------------------------------------------------
	// Name:		Concat
	// Description: None
	// ----------------------------------------------------------------
	template <typename T>
	void TPodArray<T>::Concat(const T *pElements, int Length)
	{
		InternalExpand(Length);
		MemCopy(m_pData + m_Size - Length, pElements, Length * sizeof(T));
	}

	// ----------------------------------------------------------------
	// Name:		Concat
	// Description: None
	// ----------------------------------------------------------------
	template <typename T>
	void TPodArray<T>::Concat(const TPodArray<T> &v)
	{
		Concat(v.GetPointer(), v.GetSize());
	}

	// ----------------------------------------------------------------
	// Name:		RemoveAt
	// Description: None
	// ----------------------------------------------------------------
	template <typename T>
	void TPodArray<T>::RemoveAt(int32 Index)
	{
		Assert(IsValidIndex(Index));

		for (int i = Index; i < m_Size - 1; i++)
			m_pData[i] = m_pData[i + 1];

		InternalShrink(1);
	}

	// ----------------------------------------------------------------
	// Name:		RemoveAtSwap
	// Description: O(1) erase. Does not preserve order!
	// ----------------------------------------------------------------
	template <typename T>
	void TPodArray<T>::RemoveAtSwap(int32 Index)
	{
		Assert(IsValidIndex(Index));

		m_pData[Index] = m_pData[m_Size-1];

		InternalShrink(1);
	}

	// ----------------------------------------------------------------
	// Name:		Remove
	// Description: None
	// ----------------------------------------------------------------
	template <typename T>
	bool TPodArray<T>::Remove(const T &Elem)
	{
		for (int i = 0; i < m_Size; i++)
			if (m_pData[i] == Elem)
			{
				RemoveAt(i);
				return true;
			}

		return false;
	}

	// ----------------------------------------------------------------
	// Name:		PopBack
	// Description: None
	// ----------------------------------------------------------------
	template <typename T>
	void TPodArray<T>::PopBack()
	{
		Assert(m_Size > 0);
		InternalShrink(1);
	}

	// ----------------------------------------------------------------
	// Name:		Clear
	// Description: None
	// ----------------------------------------------------------------
	template <typename T>
	void TPodArray<T>::Clear()
	{
		m_Size = 0;
	}

	// ----------------------------------------------------------------
	// Name:		ClearAndDeallocate
	// Description: None
	// ----------------------------------------------------------------
	template <typename T>
	void TPodArray<T>::ClearAndDeallocate()
	{
		Clear();
		SafeArrayDelete(m_pData);
		m_Capacity = 0;
	}

	// ----------------------------------------------------------------
	// Name:		ApplyFunctor
	// Description: None
	// ----------------------------------------------------------------
	template <typename T>
	void NFramework::TPodArray<T>::ApplyFunctor(TFunctor1<T&> &Functor)
	{
		for (int i = 0; i < m_Size; i++)
			Functor(m_pData[i]);
	}

	// ----------------------------------------------------------------
	// Name:		OptimizeCapacity
	// Description: None
	// ----------------------------------------------------------------
	template <typename T>
	void TPodArray<T>::OptimizeCapacity()
	{
		if (m_Size > 0)
		{
			if (m_Capacity > m_Size)
			{
				T *pData = new T [m_Size];

				MemCopy(pData, m_pData, m_Size * sizeof(T));

				delete [] m_pData;
				m_pData = pData;
				m_Capacity = m_Size;
			}
		}
		else
			ClearAndDeallocate();
	}

	// ----------------------------------------------------------------
	// Name:		SetSize
	// Description: None
	// ----------------------------------------------------------------
	template <typename T>
	void TPodArray<T>::SetSize(int Size)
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
	template <typename T>
	void TPodArray<T>::Expand(int Size)
	{
		Assert(Size > 0);
		InternalExpand(Size);
	}

	// ----------------------------------------------------------------
	// Name:		Shrink
	// Description: None
	// ----------------------------------------------------------------
	template <typename T>
	void TPodArray<T>::Shrink(int Size)
	{
		Assert(Size > 0);
		InternalShrink(Size);
	}

	// ----------------------------------------------------------------
	// Name:		Reserve
	// Description: None
	// ----------------------------------------------------------------
	template <typename T>
	void TPodArray<T>::Reserve(int Size)
	{
		InternalAllocate(Size);
	}

	// ----------------------------------------------------------------
	// Name:		GetFirst
	// Description: None
	// ----------------------------------------------------------------
	template <typename T>
	T& TPodArray<T>::GetFirst()
	{
		Assert(m_Size > 0);
		return m_pData[0];
	}

	// ----------------------------------------------------------------
	// Name:		GetFirst
	// Description: None
	// ----------------------------------------------------------------
	template <typename T>
	const T& TPodArray<T>::GetFirst() const
	{
		Assert(m_Size > 0);
		return m_pData[0];
	}

	// ----------------------------------------------------------------
	// Name:		GetLast
	// Description: None
	// ----------------------------------------------------------------
	template <typename T>
	T& TPodArray<T>::GetLast()
	{
		Assert(m_Size > 0);
		return m_pData[m_Size - 1];
	}

	// ----------------------------------------------------------------
	// Name:		GetLast
	// Description: None
	// ----------------------------------------------------------------
	template <typename T>
	const T& TPodArray<T>::GetLast() const
	{
		Assert(m_Size > 0);
		return m_pData[m_Size - 1];
	}

	// ----------------------------------------------------------------
	// Name:		Find
	// Description: None
	// ----------------------------------------------------------------
	template <typename T>
	int TPodArray<T>::Find(const T &v)
	{
		for (int i = 0; i < GetSize(); i++)
			if (m_pData[i] == v)
				return i;

		return -1;
	}

	// ----------------------------------------------------------------
	// Name:		operator []
	// Description: None
	// ----------------------------------------------------------------
	template <typename T>
	T& TPodArray<T>::operator [] (int i)
	{
		Assert(IsValidIndex(i));
		return m_pData[i];
	}

	// ----------------------------------------------------------------
	// Name:		operator []
	// Description: None
	// ----------------------------------------------------------------
	template <typename T>
	const T& TPodArray<T>::operator [] (int i) const
	{
		Assert(IsValidIndex(i));
		return m_pData[i];
	}

	// ----------------------------------------------------------------
	// Name:		operator =
	// Description: None
	// ----------------------------------------------------------------
	template <typename T>
	void TPodArray<T>::operator = (const TPodArray<T> &v)
	{
		ClearAndDeallocate();

		m_Size = v.m_Size;
		m_Capacity = v.m_Size;

		if (m_Capacity > 0)
		{
			m_pData	= new T [m_Capacity];
			MemCopy(m_pData, v.m_pData, m_Size * sizeof(T));
		}
		else
			m_pData = 0x0;
	}

	// ----------------------------------------------------------------
	// Name:		operator ==
	// Description: None
	// ----------------------------------------------------------------
	template <typename T>
	bool TPodArray<T>::operator == (const TPodArray<T> &v)
	{
		if (m_Size != v.m_Size)
			return false;

		for (int i = 0; i < m_Size; i++)
		{
			if (m_pData[i] != v.m_pData[i])
				return false;
		}

		return true;
	}

	// ----------------------------------------------------------------
	// Name:		InternalExpand
	// Description: None
	// ----------------------------------------------------------------
	template <typename T>
	void TPodArray<T>::InternalExpand(int Size)
	{
		Assert(Size >= 0);

		int NewNumElements = m_Size + Size;

		if (NewNumElements > m_Capacity)
		{
			int NewCapacity = GetNewCapacity(NewNumElements);
			InternalAllocate(NewCapacity);
		}

		m_Size = NewNumElements;
	}

	// ----------------------------------------------------------------
	// Name:		InternalShrink
	// Description: None
	// ----------------------------------------------------------------
	template <typename T>
	void TPodArray<T>::InternalShrink(int Size)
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
	template <typename T>
	void TPodArray<T>::InternalAllocate(int Size)
	{
		if (m_Capacity >= Size)
			return;

		m_Capacity = Size;

		if (m_pData)
		{
			T *pData = new T [m_Capacity];

			MemCopy(pData, m_pData, m_Size * sizeof(T));

			delete [] m_pData;
			m_pData = pData;
		}
		else
			m_pData = new T [m_Capacity];
	}

	// ----------------------------------------------------------------
	// Name:		GetNewCapacity
	// Description: None
	// ----------------------------------------------------------------
	template <typename T>
	int TPodArray<T>::GetNewCapacity(int n)
	{	
		const int MinSize = 1 << 3;

		// Round n to the smallest power-of-2 that is greater than n
		n--; n |= n >> 1; n |= n >> 2; n |= n >> 4; n |= n >> 8; n |= n >> 16; n++;

		return Max(MinSize, n);
	}
}

#endif
