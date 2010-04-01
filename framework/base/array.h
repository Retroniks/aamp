// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// File: array.h
//
// Copyright (C) Markus Buretorp
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

#ifndef FRAMEWORK_ARRAY
#define FRAMEWORK_ARRAY

#include "base.h"
#include "libc.h"
#include "function.h"

namespace NFramework
{
	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	// Class:		TArray
	// Description: Generic array class
	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	template <typename T, bool bMemCopy = false>
	class TArray
	{
	public:
		// Creates a zero length array
		TArray();
		// Creates a copy of another array
		TArray(const TArray<T, bMemCopy> &v);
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
		void Append(const TArray<T, bMemCopy> &v);
		// Insert T() at the end of the array and return a reference to it
		T& PushBackEmpty();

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

		// Tries to reduce the capacity to avoid wasting storage
		void OptimizeCapacity();
		// Apply a function to each element
		void ApplyFunction(TFunction1<T&> &);
		// Find the specified element using linear search. Returns -1 if not found
		int Find(const T &v);
		// Sort array
		void Sort(bool (*pfnCompare)(const T &, const T &, void *), void *pContext = 0x0);
		// Swap two values in the array
		F_FORCEINLINE void Swap(int i0, int i1);

		// Set the size of the array
		void SetSize(int Size);
		// Increment the size of the array
		void Expand(int n);
		// Decrement the size of the array
		void Shrink(int n);
		// Ensures no reallocation occurs for any size less than the specified
		void Reserve(int Capacity);

		// Make a copy of another array
		void operator = (const TArray<T, bMemCopy> &);
		// Compares this array with the other array
		bool operator == (const TArray<T, bMemCopy> &);
		// Returns a reference to the i'th element
		F_FORCEINLINE T& operator [] (int i);
		// Returns a const reference to the i'th element
		F_FORCEINLINE const T& operator [] (int i) const;

		F_FORCEINLINE T&		GetFirst();
		F_FORCEINLINE T&		GetLast();
		F_FORCEINLINE const T&	GetFirst()					const;
		F_FORCEINLINE const T&	GetLast()					const;
		F_FORCEINLINE const T*	GetPtr()					const	{ return m_pData; }
		F_FORCEINLINE T*		GetPtr()							{ return m_pData; }
		F_FORCEINLINE int		GetSize()					const	{ return m_Size; }
		F_FORCEINLINE int		GetCapacity()				const	{ return m_Capacity; }
		F_FORCEINLINE bool		IsEmpty()					const	{ return m_Size == 0; }
		F_FORCEINLINE bool		IsNotEmpty()				const	{ return m_Size > 0; }
		F_FORCEINLINE bool		IsValidIndex(int iIndex)	const	{ return iIndex >= 0 && iIndex < m_Size; }

	private:
		F_FORCEINLINE int		GetCapacityFromSize(int Size);
		F_FORCEINLINE void 		Construct(T *pPtr, int iIndex, const T &Value);
		F_FORCEINLINE void 		Construct(T *pPtr, int iStart, int iEnd, const T &Value);
		F_FORCEINLINE void 		Construct(T *pPtr, int iStart, int iEnd, const T *pValues);
		F_FORCEINLINE void 		Destruct(T *pPtr, int iIndex);
		F_FORCEINLINE void 		Destruct(T *pPtr, int iStart, int iEnd);
		F_FORCEINLINE void		Copy(T &rDst, const T &rSrc);

		void QuickSort(int i0, int i1, bool (*pfnCompare)(const T &, const T &, void *), void *pContext);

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
	template <typename T, bool bMemCopy>
	TArray<T, bMemCopy>::TArray()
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
	template <typename T, bool bMemCopy>
	TArray<T, bMemCopy>::TArray(const TArray<T, bMemCopy> &v)
	{
		m_Size = v.m_Size;
		m_Capacity = v.m_Size;
		m_bUserAllocated = false;

		if (m_Capacity > 0)
		{
			m_pData	= (T*)FNew int8 [sizeof(T) * m_Capacity];
			Construct(m_pData, 0, m_Size, v.m_pData);
		}
		else
			m_pData = 0x0;
	}

	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	// Function:	TArray
	// Description: N/A
	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	template <typename T, bool bMemCopy>
	TArray<T, bMemCopy>::TArray(void *pMem, int nBytes)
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
	template <typename T, bool bMemCopy>
	TArray<T, bMemCopy>::~TArray()
	{
		ClearAndDeallocate();
	}

	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	// Function:	InsertAt
	// Description: N/A
	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	template <typename T, bool bMemCopy>
	void TArray<T, bMemCopy>::InsertAt(int iIndex, const T &Element)
	{
		InternalExpand(1);
		F_ASSERT(IsValidIndex(iIndex));

		if (m_Size > 1)
		{
			Construct(m_pData, m_Size-1, m_pData[m_Size-2]);

			for (int i = m_Size - 3; i >= iIndex; i--)
				Copy(m_pData[i+1], m_pData[i]);

			Copy(m_pData[iIndex], Element);
		}
		else
			Construct(m_pData, 0, Element);
	}

	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	// Function:	PushBack
	// Description: N/A
	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	template <typename T, bool bMemCopy>
	void TArray<T, bMemCopy>::PushBack(const T &Element)
	{
		InternalExpand(1);
		Construct(m_pData, m_Size - 1, Element);
	}

	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	// Function:	Append
	// Description: N/A
	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	template <typename T, bool bMemCopy>
	void TArray<T, bMemCopy>::Append(const T *pElements, int Length)
	{
		InternalExpand(Length);
		Construct(m_pData, m_Size - Length, m_Size, pElements);
	}

	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	// Function:	Append
	// Description: N/A
	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	template <typename T, bool bMemCopy>
	void TArray<T, bMemCopy>::Append(const TArray<T, bMemCopy> &v)
	{
		Append(v.GetPtr(), v.GetSize());
	}

	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	// Function:	PushBackEmpty
	// Description: N/A
	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	template <typename T, bool bMemCopy>
	T& TArray<T, bMemCopy>::PushBackEmpty()
	{
		PushBack(T());
		return GetLast();
	}

	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	// Function:	RemoveAt
	// Description: N/A
	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	template <typename T, bool bMemCopy>
	void TArray<T, bMemCopy>::RemoveAt(int32 iIndex)
	{
		F_ASSERT(IsValidIndex(iIndex));

		for (int i = iIndex; i < m_Size - 1; i++)
			Copy(m_pData[i], m_pData[i+1]);

		Destruct(m_pData, m_Size-1);
		InternalShrink(1);
	}

	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	// Function:	RemoveAtSwap
	// Description: O(1) erase. Does not preserve order!
	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	template <typename T, bool bMemCopy>
	void TArray<T, bMemCopy>::RemoveAtSwap(int32 iIndex)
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
	template <typename T, bool bMemCopy>
	bool TArray<T, bMemCopy>::Remove(const T &Elem)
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
	template <typename T, bool bMemCopy>
	void TArray<T, bMemCopy>::PopBack()
	{
		F_ASSERT(m_Size > 0);
		Destruct(m_pData, m_Size-1);
		InternalShrink(1);
	}

	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	// Function:	Clear
	// Description: N/A
	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	template <typename T, bool bMemCopy>
	void TArray<T, bMemCopy>::Clear()
	{
		Destruct(m_pData, 0, m_Size);
		m_Size = 0;
	}

	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	// Function:	ClearAndDeallocate
	// Description: N/A
	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	template <typename T, bool bMemCopy>
	void TArray<T, bMemCopy>::ClearAndDeallocate()
	{
		Clear();

		if (!m_bUserAllocated)
			delete [] (int8*)m_pData;
	
		m_bUserAllocated = false;
		m_Capacity = 0;
		m_pData = 0x0;
	}

	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	// Function:	ApplyFunction
	// Description: N/A
	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	template <typename T, bool bMemCopy>
	void NFramework::TArray<T, bMemCopy>::ApplyFunction(TFunction1<T&> &Function)
	{
		for (int i = 0; i < m_Size; i++)
			Function(m_pData[i]);
	}

	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	// Function:	OptimizeCapacity
	// Description: N/A
	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	template <typename T, bool bMemCopy>
	void TArray<T, bMemCopy>::OptimizeCapacity()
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
	template <typename T, bool bMemCopy>
	void TArray<T, bMemCopy>::SetSize(int Size)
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
	template <typename T, bool bMemCopy>
	void TArray<T, bMemCopy>::Expand(int n)
	{
		F_ASSERT(n > 0);
		InternalExpand(n);
		Construct(m_pData, m_Size - n, m_Size, T());
	}

	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	// Function:	Shrink
	// Description: N/A
	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	template <typename T, bool bMemCopy>
	void TArray<T, bMemCopy>::Shrink(int n)
	{
		F_ASSERT(n > 0);
		Destruct(m_pData, m_Size - n, m_Size);
		InternalShrink(n);
	}

	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	// Function:	Reserve
	// Description: N/A
	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	template <typename T, bool bMemCopy>
	void TArray<T, bMemCopy>::Reserve(int Capacity)
	{
		InternalAllocate(Capacity);
	}

	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	// Function:	GetFirst
	// Description: N/A
	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	template <typename T, bool bMemCopy>
	T& TArray<T, bMemCopy>::GetFirst()
	{
		F_ASSERT(m_Size > 0);
		return m_pData[0];
	}

	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	// Function:	GetFirst
	// Description: N/A
	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	template <typename T, bool bMemCopy>
	const T& TArray<T, bMemCopy>::GetFirst() const
	{
		F_ASSERT(m_Size > 0);
		return m_pData[0];
	}

	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	// Function:	GetLast
	// Description: N/A
	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	template <typename T, bool bMemCopy>
	T& TArray<T, bMemCopy>::GetLast()
	{
		F_ASSERT(m_Size > 0);
		return m_pData[m_Size - 1];
	}

	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	// Function:	GetLast
	// Description: N/A
	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	template <typename T, bool bMemCopy>
	const T& TArray<T, bMemCopy>::GetLast() const
	{
		F_ASSERT(m_Size > 0);
		return m_pData[m_Size - 1];
	}

	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	// Function:	Find
	// Description: N/A
	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	template <typename T, bool bMemCopy>
	int TArray<T, bMemCopy>::Find(const T &v)
	{
		for (int i = 0; i < GetSize(); i++)
			if (m_pData[i] == v)
				return i;

		return -1;
	}

	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	// Function:	Swap
	// Description: N/A
	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	template <typename T, bool bMemCopy>
	void TArray<T, bMemCopy>::Swap(int i0, int i1)
	{
		F_ASSERT(IsValidIndex(i0) && IsValidIndex(i1));

		if (i0 != i1)
		{
			T Temp;
			Copy(Temp, m_pData[i0]);
			Copy(m_pData[i0], m_pData[i1]);
			Copy(m_pData[i1], Temp);
		}
	}

	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	// Function:	Sort
	// Description: N/A
	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	template <typename T, bool bMemCopy>
	void TArray<T, bMemCopy>::Sort(bool (*pfnCompare)(const T &, const T &, void *), void *pContext)
	{
		QuickSort(0, m_Size-1, pfnCompare, pContext);
	}

	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	// Function:	QuickSort
	// Description: Not optimized
	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	template <typename T, bool bMemCopy>
	void TArray<T, bMemCopy>::QuickSort(int i0, int i1, bool (*pfnCompare)(const T &, const T &, void *), void *pContext)
	{
		while (i1 > i0)
		{
			// Pick pivot element
			int iMid = (i0+i1) >> 1;
			int iPivot;
			const T &Low = m_pData[i0];
			const T &Mid = m_pData[iMid];
			const T &High = m_pData[i1];

			if (pfnCompare(Low, Mid, pContext))
			{
				if (pfnCompare(High, Low, pContext))
					iPivot = i0;
				else if (pfnCompare(High, Mid, pContext))
					iPivot = i1;
				else
					iPivot = iMid;
			}
			else
			{
				if (pfnCompare(High, Mid, pContext))
					iPivot = iMid;
				else if (pfnCompare(High, Low, pContext))
					iPivot = i1;
				else
					iPivot = i0;
			}

			// Split
			int iSplit = i0;
			T Pivot;

			Copy(Pivot, m_pData[iPivot]);
			Swap(iPivot, i1);

			for (int i = i0; i < i1; i++)
			{
				if (pfnCompare(m_pData[i], Pivot, pContext))
					Swap(i, iSplit++);
			}

			Swap(iSplit, i1);

			// Sort
			QuickSort(i0, iSplit-1, pfnCompare, pContext);
			//QuickSort(iSplit+1, i1);
			i0 = iSplit+1;
		}
	}

	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	// Function:	operator []
	// Description: N/A
	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	template <typename T, bool bMemCopy>
	T& TArray<T, bMemCopy>::operator [] (int i)
	{
		F_ASSERT(IsValidIndex(i));
		return m_pData[i];
	}

	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	// Function:	operator []
	// Description: N/A
	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	template <typename T, bool bMemCopy>
	const T& TArray<T, bMemCopy>::operator [] (int i) const
	{
		F_ASSERT(IsValidIndex(i));
		return m_pData[i];
	}

	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	// Function:	operator =
	// Description: N/A
	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	template <typename T, bool bMemCopy>
	void TArray<T, bMemCopy>::operator = (const TArray<T, bMemCopy> &v)
	{
		Clear();
		Reserve(v.m_Size);

		m_Size = v.m_Size;
		Construct(m_pData, 0, m_Size, v.m_pData);
	}

	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	// Function:	operator ==
	// Description: N/A
	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	template <typename T, bool bMemCopy>
	bool TArray<T, bMemCopy>::operator == (const TArray<T, bMemCopy> &v)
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
	template <typename T, bool bMemCopy>
	void TArray<T, bMemCopy>::InternalExpand(int n)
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
	template <typename T, bool bMemCopy>
	void TArray<T, bMemCopy>::InternalShrink(int n)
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
	template <typename T, bool bMemCopy>
	void TArray<T, bMemCopy>::InternalAllocate(int Capacity, bool bAllocShrink)
	{
		if (Capacity <= m_Capacity)
		{
			if (m_bUserAllocated || !bAllocShrink || Capacity == m_Capacity)
				return;
		}
		else if (m_bUserAllocated)
		{
//			F_TRACEALWAYS("ARRAY OUT OF USER-MEMORY. HALTING!\n");
//			F_BREAKPOINT;
		}

		m_Capacity = Capacity;

		if (m_pData)
		{
			T *pData = (T*)FNew int8 [sizeof(T) * m_Capacity];

			for (int i = 0; i < m_Size; i++)
				Construct(pData, i, m_pData[i]);

			Destruct(m_pData, 0, m_Size);

			if (m_bUserAllocated)
				m_bUserAllocated = false;
			else
				delete [] (int8*)m_pData;

			m_pData = pData;
		}
		else
			m_pData = (T*)FNew int8 [sizeof(T) * m_Capacity];
	}

	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	// Function:	GetCapacityFromSize
	// Description: N/A
	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	template <typename T, bool bMemCopy>
	int TArray<T, bMemCopy>::GetCapacityFromSize(int n)
	{	
		const int MinSize = 1 << 3;
		return Max(MinSize, FRoundToGreaterPow2(n));
	}

	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	// Function:	Construct
	// Description: N/A
	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	template <typename T, bool bMemCopy>
	void TArray<T, bMemCopy>::Construct(T *pPtr, int iIndex, const T &Value)
	{
		if (bMemCopy)
		{
			FMemCopy(pPtr+iIndex, &Value, sizeof(T));
		}
		else
		{
			FPlacementNew (pPtr+iIndex) T(Value);
		}
	}

	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	// Function:	Construct
	// Description: N/A
	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	template <typename T, bool bMemCopy>
	void TArray<T, bMemCopy>::Construct(T *pPtr, int iStart, int iEnd, const T &Value)
	{
		for (int i = iStart; i < iEnd; i++)
			Construct(pPtr, i, Value);
	}

	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	// Function:	Construct
	// Description: N/A
	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	template <typename T, bool bMemCopy>
	void TArray<T, bMemCopy>::Construct(T *pPtr, int iStart, int iEnd, const T *pValues)
	{
		if (bMemCopy)
		{
			FMemCopy(pPtr+iStart, pValues, sizeof(T)*(iEnd-iStart));
		}
		else
		{
			for (int i = iStart; i < iEnd; i++)
				Construct(pPtr, i, pValues[i-iStart]);
		}
	}

	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	// Function:	Destruct
	// Description: N/A
	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	template <typename T, bool bMemCopy>
	void TArray<T, bMemCopy>::Destruct(T *pPtr, int iIndex)
	{
		if (!bMemCopy)
			pPtr[iIndex].~T();
	}

	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	// Function:	Destruct
	// Description: N/A
	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	template <typename T, bool bMemCopy>
	void TArray<T, bMemCopy>::Destruct(T *pPtr, int iStart, int iEnd)
	{	
		if (!bMemCopy)
		{
			for (int i = iStart; i < iEnd; i++)
				Destruct(pPtr, i);
		}
	}

	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	// Function:	Copy
	// Description: N/A
	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	template <typename T, bool bMemCopy>
	void TArray<T, bMemCopy>::Copy(T &rDst, const T &rSrc)
	{
		if (bMemCopy)
			FMemCopy(&rDst, &rSrc, sizeof(T));
		else
			rDst = rSrc;
	}

	////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	// Class:		TArrayPOD
	// Description: Only for POD types
	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	template <typename T>
	class TArrayPOD : public TArray<T, true>
	{
	public:
		TArrayPOD() { }
		TArrayPOD(const TArrayPOD<T> &v) : TArray<T, true>(v) { }
		~TArrayPOD() { TArray<T, true>::ClearAndDeallocate(); }

		void operator = (const TArrayPOD<T> &v) { TArray<T, true>::operator = (v); }
	};

	////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	// Class:		TInplaceArray
	// Description: Array using inplace memory (stack)
	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	template <typename T, int SIZE, bool bMemCopy = false>
	class TInplaceArray : public TArray<T, bMemCopy>
	{
	public:
		TInplaceArray() : TArray<T, bMemCopy>(m_StaticData, sizeof(m_StaticData)) { }
		TInplaceArray(const TInplaceArray<T, SIZE, bMemCopy> &Array) : TArray<T, bMemCopy>(m_StaticData, sizeof(m_StaticData)) { TArray<T, bMemCopy>::operator = (Array); }
		~TInplaceArray() { TArray<T, bMemCopy>::ClearAndDeallocate(); }

		void operator = (const TInplaceArray<T, SIZE, bMemCopy> &Array) { TArray<T, bMemCopy>::operator = (Array); }

	private:
		int8 m_StaticData[SIZE*sizeof(T)];
	};

	////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	// Class:		TFixedArray
	// Description: Array with fixed size
	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	template <typename T>
	class TFixedArray
	{
	public:
		TFixedArray(int Size)
		{
			m_Size = Size;
			m_pData = FNew T [Size];
		}

		~TFixedArray()
		{
			F_SAFEARRAYDELETE(m_pData);
		}

		F_FORCEINLINE T* GetPtr()							{ return m_pData; }
		F_FORCEINLINE int GetSize()					const	{ return m_Size; }
		F_FORCEINLINE const T* GetPtr()				const	{ return m_pData; }
		F_FORCEINLINE T& operator [](int i)					{ F_ASSERT(IsValidIndex(i)); return m_pData[i]; }
		F_FORCEINLINE const T& operator [](int i)	const	{ F_ASSERT(IsValidIndex(i)); return m_pData[i]; }
		F_FORCEINLINE bool IsValidIndex(int iIndex) const	{ return iIndex >= 0 && iIndex < m_Size; }

	private:
		TFixedArray(const TFixedArray<T> &v) { }
		void operator = (const TFixedArray<T> &) { }

		int32	m_Size;
		T*		m_pData;
	};
}

#endif
