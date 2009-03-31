// ----------------------------------------------------------------
// File: array.h
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#ifndef FRAMEWORK_ARRAY
#define FRAMEWORK_ARRAY

#include "base.h"
#include "functor.h"

namespace NFramework
{
	// ----------------------------------------------------------------
	// Class:		TArray
	// Description: General array, handles C++ objects correctly.
	// ----------------------------------------------------------------
	template <typename T>
	class TArray
	{
	public:
		// Creates a zero length array
		TArray();
		// Creates a copy of another array
		TArray(const TArray<T> &v);
		// Creates an array from a pointer and a length
		TArray(const T *pValues, int Length);
		// Deallocates array memory
		~TArray();

		// Insert an element at the specified index
		void InsertAt(int Index, const T &Element);
		// Insert at the end of the array
		void PushBack(const T &Element);
		// Insert another array the end of the array
		void Concat(const T *pElements, int Length);
		// Insert another array the end of the array
		void Concat(const TArray<T> &v);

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

		// Find the specified element using linear search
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

		// Make a copy of another array
		void operator = (const TArray<T> &);
		// Compares this array with the other array
		bool operator == (const TArray<T> &);
		// Returns a reference to the i'th element
		FW_FORCEINLINE T& operator [] (int i);
		// Returns a const reference to the i'th element
		FW_FORCEINLINE const T& operator [] (int i) const;

		FW_FORCEINLINE T&		GetFirst();
		FW_FORCEINLINE T&		GetLast();
		FW_FORCEINLINE const T&	GetFirst()				const;
		FW_FORCEINLINE const T&	GetLast()				const;
		FW_FORCEINLINE const T*	GetPointer()			const	{ return m_pData; }
		FW_FORCEINLINE T*		GetPointer()					{ return m_pData; }
		FW_FORCEINLINE int		GetSize()				const	{ return m_Size; }
		FW_FORCEINLINE bool		IsEmpty()				const	{ return m_Size == 0; }
		FW_FORCEINLINE bool		IsNotEmpty()			const	{ return m_Size > 0; }
		FW_FORCEINLINE bool		IsValidIndex(int Index) const	{ return Index >= 0 && Index < m_Size; }

	private:
		FW_FORCEINLINE int		GetNewCapacity(int Size);
		FW_FORCEINLINE void 	Construct(T *pPtr, int Index, const T &Value);
		FW_FORCEINLINE void 	Construct(T *pPtr, int Start, int End, const T &Value);
		FW_FORCEINLINE void 	Destruct(T *pPtr, int Index);
		FW_FORCEINLINE void 	Destruct(T *pPtr, int Start, int End);

		void InternalExpand(int Size);
		void InternalShrink(int Size);
		void InternalAllocate(int Size);

	private:
		int32	m_Size;
		int32	m_Capacity;
		T*		m_pData;
	};

	// ----------------------------------------------------------------
	// Function:	None
	// Description: None
	// ----------------------------------------------------------------
	template <typename T>
	TArray<T>::TArray()
	{
		m_Size		= 0;
		m_Capacity	= 0;
		m_pData		= 0x0;
	}

	// ----------------------------------------------------------------
	// Function:	None
	// Description: None
	// ----------------------------------------------------------------
	template <typename T>
	TArray<T>::TArray(const TArray<T> &v)
	{
		m_Size = v.m_Size;
		m_Capacity = v.m_Size;

		if (m_Capacity > 0)
			m_pData	= (T*)new int8 [sizeof(T) * m_Capacity];
		else
			m_pData = 0x0;

		for (int i = 0; i < m_Size; i++)
			Construct(m_pData, i, v.m_pData[i]);
	}

	// ----------------------------------------------------------------
	// Function:	None
	// Description: None
	// ----------------------------------------------------------------
	template <typename T>
	TArray<T>::TArray(const T *pValues, int Length)
	{
		m_Size		= 0;
		m_Capacity	= 0;
		m_pData		= 0x0;

		Concat(pValues, Length);
	}

	// ----------------------------------------------------------------
	// Function:	None
	// Description: None
	// ----------------------------------------------------------------
	template <typename T>
	TArray<T>::~TArray()
	{
		ClearAndDeallocate();
	}

	// ----------------------------------------------------------------
	// Function:	InsertAt
	// Description: None
	// ----------------------------------------------------------------
	template <typename T>
	void TArray<T>::InsertAt(int Index, const T &Element)
	{
		InternalExpand(1);
		FW_ASSERT(IsValidIndex(Index));

		if (m_Size > 1)
		{
			Construct(m_pData, m_Size-1, m_pData[m_Size-2]);

			for (int i = m_Size - 3; i >= Index; i--)
				m_pData[i+1] = m_pData[i];

			m_pData[Index] = Element;
		}
		else
			Construct(m_pData, 0, Element);
	}

	// ----------------------------------------------------------------
	// Function:	PushBack
	// Description: None
	// ----------------------------------------------------------------
	template <typename T>
	void TArray<T>::PushBack(const T &Element)
	{
		InternalExpand(1);
		Construct(m_pData, m_Size - 1, Element);
	}

	// ----------------------------------------------------------------
	// Function:	Concat
	// Description: None
	// ----------------------------------------------------------------
	template <typename T>
	void TArray<T>::Concat(const T *pElements, int Length)
	{
		InternalExpand(Length);

		for (int i = 0; i < Length; i++)
			Construct(m_pData, m_Size + i - Length, pElements[i]);
	}

	// ----------------------------------------------------------------
	// Function:	Concat
	// Description: None
	// ----------------------------------------------------------------
	template <typename T>
	void TArray<T>::Concat(const TArray<T> &v)
	{
		Concat(v.GetPointer(), v.GetSize());
	}

	// ----------------------------------------------------------------
	// Function:	RemoveAt
	// Description: None
	// ----------------------------------------------------------------
	template <typename T>
	void TArray<T>::RemoveAt(int32 Index)
	{
		FW_ASSERT(IsValidIndex(Index));

		for (int i = Index; i < m_Size - 1; i++)
			m_pData[i] = m_pData[i+1];

		Destruct(m_pData, m_Size-1);
		InternalShrink(1);
	}

	// ----------------------------------------------------------------
	// Function:	RemoveAtSwap
	// Description: O(1) erase. Does not preserve order!
	// ----------------------------------------------------------------
	template <typename T>
	void TArray<T>::RemoveAtSwap(int32 Index)
	{
		FW_ASSERT(IsValidIndex(Index));
		Destruct(m_pData, Index);

		if (Index != m_Size-1)
		{
			Construct(m_pData, Index, m_pData[m_Size-1]);
			Destruct(m_pData, m_Size-1);
		}

		InternalShrink(1);
	}

	// ----------------------------------------------------------------
	// Function:	Remove
	// Description: None
	// ----------------------------------------------------------------
	template <typename T>
	bool TArray<T>::Remove(const T &Elem)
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
	// Function:	PopBack
	// Description: None
	// ----------------------------------------------------------------
	template <typename T>
	void TArray<T>::PopBack()
	{
		FW_ASSERT(m_Size > 0);
		Destruct(m_pData, m_Size-1);
		InternalShrink(1);
	}

	// ----------------------------------------------------------------
	// Function:	Clear
	// Description: None
	// ----------------------------------------------------------------
	template <typename T>
	void TArray<T>::Clear()
	{
		Destruct(m_pData, 0, m_Size);
		m_Size = 0;
	}

	// ----------------------------------------------------------------
	// Function:	ClearAndDeallocate
	// Description: None
	// ----------------------------------------------------------------
	template <typename T>
	void TArray<T>::ClearAndDeallocate()
	{
		Clear();
		delete [] (int8*)m_pData;
		m_Capacity = 0;
		m_pData = 0x0;
	}

	// ----------------------------------------------------------------
	// Function:	ApplyFunctor
	// Description: None
	// ----------------------------------------------------------------
	template <typename T>
	void NFramework::TArray<T>::ApplyFunctor(TFunctor1<T&> &Functor)
	{
		for (int i = 0; i < m_Size; i++)
			Functor(m_pData[i]);
	}

	// ----------------------------------------------------------------
	// Function:	OptimizeCapacity
	// Description: None
	// ----------------------------------------------------------------
	template <typename T>
	void TArray<T>::OptimizeCapacity()
	{
		if (m_Size > 0)
			InternalAllocate(m_Size);
		else
			ClearAndDeallocate();
	}

	// ----------------------------------------------------------------
	// Function:	SetSize
	// Description: None
	// ----------------------------------------------------------------
	template <typename T>
	void TArray<T>::SetSize(int Size)
	{
		FW_ASSERT(Size >= 0);

		if (Size > m_Size)
			Expand(Size - m_Size);
		else if (Size < m_Size)
			Shrink(m_Size - Size);
	}

	// ----------------------------------------------------------------
	// Function:	Expand
	// Description: None
	// ----------------------------------------------------------------
	template <typename T>
	void TArray<T>::Expand(int Size)
	{
		FW_ASSERT(Size > 0);
		InternalExpand(Size);
		Construct(m_pData, m_Size - Size, m_Size, T());
	}

	// ----------------------------------------------------------------
	// Function:	Shrink
	// Description: None
	// ----------------------------------------------------------------
	template <typename T>
	void TArray<T>::Shrink(int Size)
	{
		FW_ASSERT(Size > 0);
		Destruct(m_pData, m_Size - Size, m_Size);
		InternalShrink(Size);
	}

	// ----------------------------------------------------------------
	// Function:	Reserve
	// Description: None
	// ----------------------------------------------------------------
	template <typename T>
	void TArray<T>::Reserve(int Size)
	{
		InternalAllocate(Size);
	}

	// ----------------------------------------------------------------
	// Function:	GetFirst
	// Description: None
	// ----------------------------------------------------------------
	template <typename T>
	T& TArray<T>::GetFirst()
	{
		FW_ASSERT(m_Size > 0);
		return m_pData[0];
	}

	// ----------------------------------------------------------------
	// Function:	GetFirst
	// Description: None
	// ----------------------------------------------------------------
	template <typename T>
	const T& TArray<T>::GetFirst() const
	{
		FW_ASSERT(m_Size > 0);
		return m_pData[0];
	}

	// ----------------------------------------------------------------
	// Function:	GetLast
	// Description: None
	// ----------------------------------------------------------------
	template <typename T>
	T& TArray<T>::GetLast()
	{
		FW_ASSERT(m_Size > 0);
		return m_pData[m_Size - 1];
	}

	// ----------------------------------------------------------------
	// Function:	GetLast
	// Description: None
	// ----------------------------------------------------------------
	template <typename T>
	const T& TArray<T>::GetLast() const
	{
		FW_ASSERT(m_Size > 0);
		return m_pData[m_Size - 1];
	}

	// ----------------------------------------------------------------
	// Function:	Find
	// Description: None
	// ----------------------------------------------------------------
	template <typename T>
	int TArray<T>::Find(const T &v)
	{
		for (int i = 0; i < GetSize(); i++)
			if (m_pData[i] == v)
				return i;

		return -1;
	}

	// ----------------------------------------------------------------
	// Function:	operator []
	// Description: None
	// ----------------------------------------------------------------
	template <typename T>
	T& TArray<T>::operator [] (int i)
	{
		FW_ASSERT(IsValidIndex(i));
		return m_pData[i];
	}

	// ----------------------------------------------------------------
	// Function:	operator []
	// Description: None
	// ----------------------------------------------------------------
	template <typename T>
	const T& TArray<T>::operator [] (int i) const
	{
		FW_ASSERT(IsValidIndex(i));
		return m_pData[i];
	}

	// ----------------------------------------------------------------
	// Function:	operator =
	// Description: None
	// ----------------------------------------------------------------
	template <typename T>
	void TArray<T>::operator = (const TArray<T> &v)
	{
		Clear();
		Reserve(v.m_Size);

		m_Size = v.m_Size;

		for (int i = 0; i < m_Size; i++)
			Construct(m_pData, i, v.m_pData[i]);
	}

	// ----------------------------------------------------------------
	// Function:	operator ==
	// Description: None
	// ----------------------------------------------------------------
	template <typename T>
	bool TArray<T>::operator == (const TArray<T> &v)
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
	// Function:	InternalExpand
	// Description: None
	// ----------------------------------------------------------------
	template <typename T>
	void TArray<T>::InternalExpand(int Size)
	{
		FW_ASSERT(Size >= 0);

		int NewNumElements = m_Size + Size;

		if (NewNumElements > m_Capacity)
		{
			int NewCapacity = GetNewCapacity(NewNumElements);
			InternalAllocate(NewCapacity);
		}

		m_Size = NewNumElements;
	}

	// ----------------------------------------------------------------
	// Function:	InternalShrink
	// Description: None
	// ----------------------------------------------------------------
	template <typename T>
	void TArray<T>::InternalShrink(int Size)
	{
		FW_ASSERT(Size >= 0);

		m_Size -= Size;

		if (m_Size <= 0)
			m_Size = 0;
	}

	// ----------------------------------------------------------------
	// Function:	InternalAllocate
	// Description: None
	// ----------------------------------------------------------------
	template <typename T>
	void TArray<T>::InternalAllocate(int Size)
	{
		if (Size < m_Size)
			return;

		m_Capacity = Size;

		if (m_pData)
		{
			T *pData = (T*)new int8 [sizeof(T) * m_Capacity];

			for (int i = 0; i < m_Size; i++)
				Construct(pData, i, m_pData[i]);

			Destruct(m_pData, 0, m_Size);

			delete [] (int8*)m_pData;
			m_pData = pData;
		}
		else
			m_pData = (T*)new int8 [sizeof(T) * m_Capacity];
	}

	// ----------------------------------------------------------------
	// Function:	GetNewCapacity
	// Description: None
	// ----------------------------------------------------------------
	template <typename T>
	int TArray<T>::GetNewCapacity(int n)
	{	
		const int MinSize = 1 << 3;

		// Round n to the smallest power-of-2 that is greater than n
		n--; n |= n >> 1; n |= n >> 2; n |= n >> 4; n |= n >> 8; n |= n >> 16; n++;

		return Max(MinSize, n);
	}

	// ----------------------------------------------------------------
	// Function:	Construct
	// Description: None
	// ----------------------------------------------------------------
	template <typename T>
	void TArray<T>::Construct(T *pPtr, int Index, const T &Value)
	{
#ifdef FW_MEMORYMANAGER
#undef new
		new (pPtr+Index) T(Value);
#define new new(__FILE__, __LINE__)
#else
		new (pPtr+Index) T(Value);
#endif
	}

	// ----------------------------------------------------------------
	// Function:	Construct
	// Description: None
	// ----------------------------------------------------------------
	template <typename T>
	void TArray<T>::Construct(T *pPtr, int Start, int End, const T &Value)
	{	
		for (int i = Start; i < End; i++)
			Construct(pPtr, i, Value);
	}

	// ----------------------------------------------------------------
	// Function:	Destruct
	// Description: None
	// ----------------------------------------------------------------
	template <typename T>
	void TArray<T>::Destruct(T *pPtr, int Index)
	{	
		pPtr[Index].~T();
	}

	// ----------------------------------------------------------------
	// Function:	Destruct
	// Description: None
	// ----------------------------------------------------------------
	template <typename T>
	void TArray<T>::Destruct(T *pPtr, int Start, int End)
	{	
		for (int i = Start; i < End; i++)
			Destruct(pPtr, i);
	}
}

#endif
