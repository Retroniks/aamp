// ----------------------------------------------------------------
// File: arrayview.h
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#pragma once

#include <type_traits>
#include <framework/base/container/array.h>

// ----------------------------------------------------------------
// Class:		FArrayView
// Description:	Non-owning view over contiguous array
// ----------------------------------------------------------------
template <typename T>
class FArrayView
{
public:
	// Constructs an empty view
	FArrayView();
	// Constructs a view from pointer and length
	FArrayView(T* pData, int Num);
	// Constructs a view from C array
	template <int N>
	FArrayView(T(&aArray)[N]);
	// Constructs a view from FArray
	template <uint TMemAlignment>
	FArrayView(FArray<T, TMemAlignment>& rArray);
	// Constructs a view from const FArray (only for const T)
	template <uint TMemAlignment, typename U = T, typename = std::enable_if_t<std::is_const<U>::value>>
	FArrayView(const FArray<std::remove_const_t<T>, TMemAlignment>& rArray);

	// Returns a subview [iStart, iStart+Length)
	FArrayView<T> Slice(int iStart, int Length) const;
	// Returns a subview from iStart to end
	FArrayView<T> SliceFrom(int iStart) const;
	// Returns a subview of the first Length elements
	FArrayView<T> SliceFirst(int Length) const;
	// Returns a subview of the last Length elements
	FArrayView<T> SliceLast(int Length) const;

	// Returns a reference to the first value
	T& GetFirst();
	// Returns a reference to the last value
	T& GetLast();
	// Returns a const reference to the first value
	const T& GetFirst() const;
	// Returns a const reference to the last value
	const T& GetLast() const;
	// Returns a pointer to the first value
	F_INLINE T* GetPtr() const { return m_pData; }
	// Returns the number of values in the view
	F_INLINE int GetNum() const { return m_Num; }
	// Returns the size in bytes
	F_INLINE int GetByteSize() const { return m_Num * sizeof(T); }
	// Returns true if this view is empty
	F_INLINE bool IsEmpty() const { return m_Num == 0; }
	// Returns true if this view is non-empty
	F_INLINE bool IsNonEmpty() const { return m_Num > 0; }
	// Returns true if the specified index is valid
	F_INLINE bool IsValidIndex(int iIndex) const { return iIndex >= 0 && iIndex < m_Num; }

	// Equality comparison
	bool operator == (FArrayView<T> Other) const;
	// Inequality comparison
	F_INLINE bool operator != (FArrayView<T> Other) const { return !(*this == Other); }
	// Returns a reference to the i'th value
	T& operator [] (int i);
	// Returns a const reference to the i'th value
	const T& operator [] (int i) const;

	// Standard begin/end iterators
	F_INLINE T* begin() const noexcept { return GetPtr(); }
	F_INLINE T* end() const noexcept { return GetPtr() + GetNum(); }

private:
	T* m_pData;
	int m_Num;
};

// ----------------------------------------------------------------
// Function:	FArrayView
// Description:	N/A
// ----------------------------------------------------------------
template <typename T>
FArrayView<T>::FArrayView()
{
	m_pData = nullptr;
	m_Num = 0;
}

// ----------------------------------------------------------------
// Function:	FArrayView
// Description:	N/A
// ----------------------------------------------------------------
template <typename T>
FArrayView<T>::FArrayView(T* pData, int Num)
{
	m_pData = pData;
	m_Num = Num;
}

// ----------------------------------------------------------------
// Function:	FArrayView
// Description:	N/A
// ----------------------------------------------------------------
template <typename T>
template <int N>
FArrayView<T>::FArrayView(T(&aArray)[N])
{
	m_pData = aArray;
	m_Num = N;
}

// ----------------------------------------------------------------
// Function:	FArrayView
// Description:	N/A
// ----------------------------------------------------------------
template <typename T>
template <uint TMemAlignment>
FArrayView<T>::FArrayView(FArray<T, TMemAlignment>& rArray)
{
	m_pData = rArray.GetPtr();
	m_Num = rArray.GetNum();
}

// ----------------------------------------------------------------
// Function:	FArrayView
// Description:	N/A
// ----------------------------------------------------------------
template <typename T>
template <uint TMemAlignment, typename U, typename>
FArrayView<T>::FArrayView(const FArray<std::remove_const_t<T>, TMemAlignment>& rArray)
{
	m_pData = rArray.GetPtr();
	m_Num = rArray.GetNum();
}

// ----------------------------------------------------------------
// Function:	Slice
// Description:	N/A
// ----------------------------------------------------------------
template <typename T>
FArrayView<T> FArrayView<T>::Slice(int iStart, int Length) const
{
	F_ASSERT(iStart >= 0 && iStart <= m_Num);
	F_ASSERT(Length >= 0 && iStart + Length <= m_Num);
	return FArrayView<T>(m_pData + iStart, Length);
}

// ----------------------------------------------------------------
// Function:	SliceFrom
// Description:	N/A
// ----------------------------------------------------------------
template <typename T>
FArrayView<T> FArrayView<T>::SliceFrom(int iStart) const
{
	F_ASSERT(iStart >= 0 && iStart <= m_Num);
	return FArrayView<T>(m_pData + iStart, m_Num - iStart);
}

// ----------------------------------------------------------------
// Function:	SliceFirst
// Description:	N/A
// ----------------------------------------------------------------
template <typename T>
FArrayView<T> FArrayView<T>::SliceFirst(int Length) const
{
	F_ASSERT(Length >= 0 && Length <= m_Num);
	return FArrayView<T>(m_pData, Length);
}

// ----------------------------------------------------------------
// Function:	SliceLast
// Description:	N/A
// ----------------------------------------------------------------
template <typename T>
FArrayView<T> FArrayView<T>::SliceLast(int Length) const
{
	F_ASSERT(Length >= 0 && Length <= m_Num);
	return FArrayView<T>(m_pData + (m_Num - Length), Length);
}

// ----------------------------------------------------------------
// Function:	GetFirst
// Description:	N/A
// ----------------------------------------------------------------
template <typename T>
F_INLINE T& FArrayView<T>::GetFirst()
{
	F_ASSERT(m_Num > 0);
	return m_pData[0];
}

// ----------------------------------------------------------------
// Function:	GetFirst
// Description:	N/A
// ----------------------------------------------------------------
template <typename T>
F_INLINE const T& FArrayView<T>::GetFirst() const
{
	F_ASSERT(m_Num > 0);
	return m_pData[0];
}

// ----------------------------------------------------------------
// Function:	GetLast
// Description:	N/A
// ----------------------------------------------------------------
template <typename T>
F_INLINE T& FArrayView<T>::GetLast()
{
	F_ASSERT(m_Num > 0);
	return m_pData[m_Num - 1];
}

// ----------------------------------------------------------------
// Function:	GetLast
// Description:	N/A
// ----------------------------------------------------------------
template <typename T>
F_INLINE const T& FArrayView<T>::GetLast() const
{
	F_ASSERT(m_Num > 0);
	return m_pData[m_Num - 1];
}

// ----------------------------------------------------------------
// Function:	operator ==
// Description:	N/A
// ----------------------------------------------------------------
template <typename T>
bool FArrayView<T>::operator == (FArrayView<T> Other) const
{
	if (m_Num != Other.m_Num)
		return false;

	for (int i = 0; i < m_Num; i++)
	{
		if (m_pData[i] != Other.m_pData[i])
			return false;
	}

	return true;
}

// ----------------------------------------------------------------
// Function:	operator []
// Description:	N/A
// ----------------------------------------------------------------
template <typename T>
F_INLINE T& FArrayView<T>::operator [] (int i)
{
	F_ASSERT(IsValidIndex(i));
	return m_pData[i];
}

// ----------------------------------------------------------------
// Function:	operator []
// Description:	N/A
// ----------------------------------------------------------------
template <typename T>
F_INLINE const T& FArrayView<T>::operator [] (int i) const
{
	F_ASSERT(IsValidIndex(i));
	return m_pData[i];
}
