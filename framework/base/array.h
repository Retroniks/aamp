// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// File: array.h
//
// Copyright (C) Markus Buretorp
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

#ifndef FRAMEWORK_ARRAY
#define FRAMEWORK_ARRAY

#include "base.h"
#include "functor.h"

namespace NFramework
{
	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	// Class:		TArray
	// Description: General array, handles C++ objects correctly.
	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	template <typename T>
	class TArray
	{
	public:
		// Creates a zero length array
		TArray();
		// Creates a copy of another array
		TArray(const TArray<T> &v);
		// Creates a zero length array from user allocated memory. Growing is not possible
		TArray(void *pMem, int nBytes);
		// Deallocates array memory
		~TArray();

		// Insert an element at the specified index
		void InsertAt(int iIndex, const T &Element);
		// Insert at the end of the array
		void PushBack(const T &Element);
		// Insert another array the end of this array
		void Append(const T *pElements, int Length);
		// Insert another array the end of this array
		void Append(const TArray<T> &v);

		// Removes the element at the specified index
		void RemoveAt(int32 iIndex);
		// Removes the element at the specified index by swapping with the last element and decrementing size. This is fast but does not preserve order
		void RemoveAtSwap(int32 iIndex);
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
		void Expand(int n);
		// Decrement the size of the array
		void Shrink(int n);
		// Ensures no reallocation occurs for any size less than the specified
		void Reserve(int Capacity);

		// Make a copy of another array
		void operator = (const TArray<T> &);
		// Compares this array with the other array
		bool operator == (const TArray<T> &);
		// Returns a reference to the i'th element
		F_FORCEINLINE T& operator [] (int i);
		// Returns a const reference to the i'th element
		F_FORCEINLINE const T& operator [] (int i) const;

		F_FORCEINLINE T&		GetFirst();
		F_FORCEINLINE T&		GetLast();
		F_FORCEINLINE const T&	GetFirst()				const;
		F_FORCEINLINE const T&	GetLast()				const;
		F_FORCEINLINE const T*	GetPtr()				const	{ return m_pData; }
		F_FORCEINLINE T*		GetPtr()						{ return m_pData; }
		F_FORCEINLINE int		GetSize()				const	{ return m_Size; }
		F_FORCEINLINE bool		IsEmpty()				const	{ return m_Size == 0; }
		F_FORCEINLINE bool		IsNotEmpty()			const	{ return m_Size > 0; }
		F_FORCEINLINE bool		IsValidIndex(int iIndex) const	{ return iIndex >= 0 && iIndex < m_Size; }

	private:
		F_FORCEINLINE int		GetCapacityFromSize(int Size);
		F_FORCEINLINE void 		Construct(T *pPtr, int iIndex, const T &Value);
		F_FORCEINLINE void 		Construct(T *pPtr, int iStart, int iEnd, const T &Value);
		F_FORCEINLINE void 		Construct(T *pPtr, int iStart, int iEnd, const T *pValues);
		F_FORCEINLINE void 		Destruct(T *pPtr, int iIndex);
		F_FORCEINLINE void 		Destruct(T *pPtr, int iStart, int iEnd);

		void InternalExpand(int n);
		void InternalShrink(int n);
		void InternalAllocate(int Capacity, bool bAllowShrink = false);

	private:
		T*		m_pData;
		int32	m_Capacity;
		int32	m_Size : 31;
		bool	m_bUserAllocated : 1;
	};

	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	// Function:	TArray
	// Description: N/A
	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	template <typename T>
	TArray<T>::TArray()
	{
		m_Size = 0;
		m_pData = 0x0;
		m_Capacity = 0;
		m_bUserAllocated = false;
	}

	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	// Function:	TArray
	// Description: N/A
	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	template <typename T>
	TArray<T>::TArray(const TArray<T> &v)
	{
		m_Size = v.m_Size;
		m_Capacity = v.m_Size;
		m_bUserAllocated = false;

		if (m_Capacity > 0)
			m_pData	= (T*)new int8 [sizeof(T) * m_Capacity];
		else
			m_pData = 0x0;

		for (int i = 0; i < m_Size; i++)
			Construct(m_pData, i, v.m_pData[i]);
	}

	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	// Name:		TArray
	// Description: N/A
	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	template <typename T>
	TArray<T>::TArray(void *pMem, int nBytes)
	{
		m_Size = 0;
		m_Capacity = nBytes / sizeof(T);
		m_pData = (T*)pMem;
		m_bUserAllocated = true;
	}

	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	// Function:	~TArray
	// Description: N/A
	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	template <typename T>
	TArray<T>::~TArray()
	{
		ClearAndDeallocate();
	}

	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	// Function:	InsertAt
	// Description: N/A
	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	template <typename T>
	void TArray<T>::InsertAt(int iIndex, const T &Element)
	{
		InternalExpand(1);
		F_ASSERT(IsValidIndex(iIndex));

		if (m_Size > 1)
		{
			Construct(m_pData, m_Size-1, m_pData[m_Size-2]);

			for (int i = m_Size - 3; i >= iIndex; i--)
				m_pData[i+1] = m_pData[i];

			m_pData[iIndex] = Element;
		}
		else
			Construct(m_pData, 0, Element);
	}

	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	// Function:	PushBack
	// Description: N/A
	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	template <typename T>
	void TArray<T>::PushBack(const T &Element)
	{
		InternalExpand(1);
		Construct(m_pData, m_Size - 1, Element);
	}

	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	// Function:	Append
	// Description: N/A
	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	template <typename T>
	void TArray<T>::Append(const T *pElements, int Length)
	{
		InternalExpand(Length);

		for (int i = 0; i < Length; i++)
			Construct(m_pData, m_Size + i - Length, pElements[i]);
	}

	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	// Function:	Append
	// Description: N/A
	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	template <typename T>
	void TArray<T>::Append(const TArray<T> &v)
	{
		Append(v.GetPtr(), v.GetSize());
	}

	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	// Function:	RemoveAt
	// Description: N/A
	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	template <typename T>
	void TArray<T>::RemoveAt(int32 iIndex)
	{
		F_ASSERT(IsValidIndex(iIndex));

		for (int i = iIndex; i < m_Size - 1; i++)
			m_pData[i] = m_pData[i+1];

		Destruct(m_pData, m_Size-1);
		InternalShrink(1);
	}

	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	// Function:	RemoveAtSwap
	// Description: O(1) erase. Does not preserve order!
	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	template <typename T>
	void TArray<T>::RemoveAtSwap(int32 iIndex)
	{
		F_ASSERT(IsValidIndex(iIndex));
		Destruct(m_pData, iIndex);

		if (iIndex != m_Size-1)
		{
			Construct(m_pData, iIndex, m_pData[m_Size-1]);
			Destruct(m_pData, m_Size-1);
		}

		InternalShrink(1);
	}

	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	// Function:	Remove
	// Description: N/A
	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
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

	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	// Function:	PopBack
	// Description: N/A
	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	template <typename T>
	void TArray<T>::PopBack()
	{
		F_ASSERT(m_Size > 0);
		Destruct(m_pData, m_Size-1);
		InternalShrink(1);
	}

	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	// Function:	Clear
	// Description: N/A
	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	template <typename T>
	void TArray<T>::Clear()
	{
		Destruct(m_pData, 0, m_Size);
		m_Size = 0;
	}

	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	// Function:	ClearAndDeallocate
	// Description: N/A
	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	template <typename T>
	void TArray<T>::ClearAndDeallocate()
	{
		Clear();

		if (!m_bUserAllocated)
			delete [] (int8*)m_pData;
	
		m_bUserAllocated = false;
		m_Capacity = 0;
		m_pData = 0x0;
	}

	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	// Function:	ApplyFunctor
	// Description: N/A
	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	template <typename T>
	void NFramework::TArray<T>::ApplyFunctor(TFunctor1<T&> &Functor)
	{
		for (int i = 0; i < m_Size; i++)
			Functor(m_pData[i]);
	}

	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	// Function:	OptimizeCapacity
	// Description: N/A
	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	template <typename T>
	void TArray<T>::OptimizeCapacity()
	{
		if (m_Size > 0)
			InternalAllocate(m_Size, true);
		else
			ClearAndDeallocate();
	}

	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	// Function:	SetSize
	// Description: N/A
	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	template <typename T>
	void TArray<T>::SetSize(int Size)
	{
		F_ASSERT(Size >= 0);

		if (Size > m_Size)
			Expand(Size - m_Size);
		else if (Size < m_Size)
			Shrink(m_Size - Size);
	}

	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	// Function:	Expand
	// Description: N/A
	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	template <typename T>
	void TArray<T>::Expand(int n)
	{
		F_ASSERT(n > 0);
		InternalExpand(n);
		Construct(m_pData, m_Size - n, m_Size, T());
	}

	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	// Function:	Shrink
	// Description: N/A
	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	template <typename T>
	void TArray<T>::Shrink(int n)
	{
		F_ASSERT(n > 0);
		Destruct(m_pData, m_Size - n, m_Size);
		InternalShrink(n);
	}

	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	// Function:	Reserve
	// Description: N/A
	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	template <typename T>
	void TArray<T>::Reserve(int Capacity)
	{
		InternalAllocate(Capacity);
	}

	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	// Function:	GetFirst
	// Description: N/A
	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	template <typename T>
	T& TArray<T>::GetFirst()
	{
		F_ASSERT(m_Size > 0);
		return m_pData[0];
	}

	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	// Function:	GetFirst
	// Description: N/A
	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	template <typename T>
	const T& TArray<T>::GetFirst() const
	{
		F_ASSERT(m_Size > 0);
		return m_pData[0];
	}

	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	// Function:	GetLast
	// Description: N/A
	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	template <typename T>
	T& TArray<T>::GetLast()
	{
		F_ASSERT(m_Size > 0);
		return m_pData[m_Size - 1];
	}

	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	// Function:	GetLast
	// Description: N/A
	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	template <typename T>
	const T& TArray<T>::GetLast() const
	{
		F_ASSERT(m_Size > 0);
		return m_pData[m_Size - 1];
	}

	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	// Function:	Find
	// Description: N/A
	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	template <typename T>
	int TArray<T>::Find(const T &v)
	{
		for (int i = 0; i < GetSize(); i++)
			if (m_pData[i] == v)
				return i;

		return -1;
	}

	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	// Function:	operator []
	// Description: N/A
	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	template <typename T>
	T& TArray<T>::operator [] (int i)
	{
		F_ASSERT(IsValidIndex(i));
		return m_pData[i];
	}

	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	// Function:	operator []
	// Description: N/A
	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	template <typename T>
	const T& TArray<T>::operator [] (int i) const
	{
		F_ASSERT(IsValidIndex(i));
		return m_pData[i];
	}

	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	// Function:	operator =
	// Description: N/A
	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	template <typename T>
	void TArray<T>::operator = (const TArray<T> &v)
	{
		Clear();
		Reserve(v.m_Size);

		m_Size = v.m_Size;

		for (int i = 0; i < m_Size; i++)
			Construct(m_pData, i, v.m_pData[i]);
	}

	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	// Function:	operator ==
	// Description: N/A
	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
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

	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	// Function:	InternalExpand
	// Description: N/A
	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	template <typename T>
	void TArray<T>::InternalExpand(int n)
	{
		F_ASSERT(n >= 0);

		int NewSize = m_Size + n;
		if (NewSize > m_Capacity)
		{
			int NewCapacity = GetCapacityFromSize(NewSize);
			InternalAllocate(NewCapacity);
		}

		m_Size = NewSize;
	}

	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	// Function:	InternalShrink
	// Description: N/A
	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	template <typename T>
	void TArray<T>::InternalShrink(int n)
	{
		F_ASSERT(n >= 0);

		m_Size -= n;

		if (m_Size <= 0)
			m_Size = 0;
	}

	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	// Function:	InternalAllocate
	// Description: N/A
	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	template <typename T>
	void TArray<T>::InternalAllocate(int Capacity, bool bAllocShrink)
	{
		if (Capacity <= m_Capacity)
		{
			if (m_bUserAllocated || !bAllocShrink || Capacity == m_Capacity)
				return;
		}
		else if (m_bUserAllocated)
		{
			F_TRACEALWAYS("ARRAY OUT OF USER-MEMORY. HALTING!\n");
			F_BREAKPOINT();
		}

		m_Capacity = Capacity;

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

	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	// Function:	GetCapacityFromSize
	// Description: N/A
	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	template <typename T>
	int TArray<T>::GetCapacityFromSize(int n)
	{	
		const int MinSize = 1 << 3;

		// Round n to the smallest power-of-2 that is greater than n
		n--; n |= n >> 1; n |= n >> 2; n |= n >> 4; n |= n >> 8; n |= n >> 16; n++;

		return Max(MinSize, n);
	}

	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	// Function:	Construct
	// Description: N/A
	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	template <typename T>
	void TArray<T>::Construct(T *pPtr, int iIndex, const T &Value)
	{
#ifdef D_MEMORYDEBUG
#undef new
		new (pPtr+iIndex) T(Value);
#define new new(__FILE__, __LINE__)
#else
		new (pPtr+iIndex) T(Value);
#endif
	}

	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	// Function:	Construct
	// Description: N/A
	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	template <typename T>
	void TArray<T>::Construct(T *pPtr, int iStart, int iEnd, const T &Value)
	{	
		for (int i = iStart; i < iEnd; i++)
			Construct(pPtr, i, Value);
	}

	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	// Function:	Construct
	// Description: N/A
	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	template <typename T>
	void TArray<T>::Construct(T *pPtr, int iStart, int iEnd, const T *pValues)
	{	
		for (int i = iStart; i < iEnd; i++)
			Construct(pPtr, i, pValues[i]);
	}

	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	// Function:	Destruct
	// Description: N/A
	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	template <typename T>
	void TArray<T>::Destruct(T *pPtr, int iIndex)
	{	
		pPtr[iIndex].~T();
	}

	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	// Function:	Destruct
	// Description: N/A
	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	template <typename T>
	void TArray<T>::Destruct(T *pPtr, int iStart, int iEnd)
	{	
		for (int i = iStart; i < iEnd; i++)
			Destruct(pPtr, i);
	}

	////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	// Class:		TFixedArray
	// Description: Array with fixed capacity
	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	template <typename T>
	class TFixedArray : public TArray<T>
	{
	public:
		TFixedArray(int Size) : m_pData(new T [Size]), TArray<T>(m_pData, sizeof(T)*Size) { }
		~TFixedArray() { TArray<T>::ClearAndDeallocate(); delete [] m_pData; }

	private:
		T* m_pData;
	};

	////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	// Class:		TInplaceArray
	// Description: Array using stack memory
	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	template <typename T, int TSIZE>
	class TInplaceArray : public TArray<T>
	{
	public:
		TInplaceArray() : TArray<T>(m_Data, sizeof(m_Data)) { }
		~TInplaceArray() { TArray<T>::ClearAndDeallocate(); }

	private:
		T m_Data[TSIZE];
	};
}

#endif
