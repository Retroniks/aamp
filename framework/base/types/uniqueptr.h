// ----------------------------------------------------------------
// File: uniqueptr.h
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#pragma once

#include <framework/base/base.h>

// ----------------------------------------------------------------
// Class:		FUniquePtr
// Description:	N/A
// ----------------------------------------------------------------
template <typename T, typename TDeleter = FDefaultDeleter<T>>
class FUniquePtr
{
public:
	// Construct nullptr
	FUniquePtr(decltype(nullptr) = nullptr) : m_pPtr(nullptr) { }
	// Construct from raw pointer
	explicit FUniquePtr(T* p) : m_pPtr(p) { F_ASSERT(p != nullptr); }
	// Copy constructor
	FUniquePtr(const FUniquePtr<T, TDeleter>& rOther) : m_pPtr(rOther.m_pPtr) { rOther.m_pPtr = nullptr; }
	// Move constructor
	FUniquePtr(FUniquePtr<T, TDeleter>&& rOther) noexcept : m_pPtr(rOther.m_pPtr) { rOther.m_pPtr = nullptr; }
	// Destruct and delete pointer
	~FUniquePtr();

	// Replaces the managed pointer
	void Reset(T* p = nullptr);
	// Releases the ownership of the managed pointer if any
	T* Release();
	// Return pointer
	T* GetPtr() const { return m_pPtr; }
	// Returns true if valid pointer
	bool IsValid() const { return m_pPtr != nullptr; }

	F_INLINE T& operator * () { return *m_pPtr; }
	F_INLINE T* operator -> () { return m_pPtr; }
	F_INLINE const T* operator -> () const { return m_pPtr; }
	F_INLINE const T& operator * () const { return *m_pPtr; }
	F_INLINE operator T& () { return *m_pPtr; }
	F_INLINE operator T* () { return m_pPtr; }
	F_INLINE operator const T& () const { return *m_pPtr; }
	F_INLINE operator const T* () const { return m_pPtr; }
	F_INLINE bool operator == (T* pPtr) const { return m_pPtr == pPtr; }
	F_INLINE bool operator != (T* pPtr) const { return m_pPtr != pPtr; }

	void operator = (const FUniquePtr<T, TDeleter>& Other);
	void operator = (FUniquePtr<T, TDeleter>&&) noexcept;

private:
	mutable T* m_pPtr;
};

// ----------------------------------------------------------------
// Function:	~FUniquePtr
// Description:	N/A
// ----------------------------------------------------------------
template <typename T, typename TDeleter>
FUniquePtr<T, TDeleter>::~FUniquePtr()
{
	if (m_pPtr)
		TDeleter::Delete(m_pPtr);
}

// ----------------------------------------------------------------
// Function:	Reset
// Description:	N/A
// ----------------------------------------------------------------
template <typename T, typename TDeleter>
void FUniquePtr<T, TDeleter>::Reset(T* p)
{
	if (m_pPtr)
		TDeleter::Delete(m_pPtr);

	m_pPtr = p;
}

// ----------------------------------------------------------------
// Function:	Release
// Description:	N/A
// ----------------------------------------------------------------
template <typename T, typename TDeleter>
T* FUniquePtr<T, TDeleter>::Release()
{
	return FExchange(m_pPtr, nullptr);
}

// ----------------------------------------------------------------
// Function:	operator =
// Description:	N/A
// ----------------------------------------------------------------
template <typename T, typename TDeleter>
void FUniquePtr<T, TDeleter>::operator = (const FUniquePtr<T, TDeleter>& Other)
{
	if (this != &Other)
	{
		Reset(Other.m_pPtr);
		Other.m_pPtr = nullptr;
	}
}

// ----------------------------------------------------------------
// Function:	operator =
// Description:	N/A
// ----------------------------------------------------------------
template <typename T, typename TDeleter>
void FUniquePtr<T, TDeleter>::operator = (FUniquePtr<T, TDeleter>&& rOther) noexcept
{
	if (this != &rOther)
	{
		Reset(rOther.m_pPtr);
		rOther.m_pPtr = nullptr;
	}
}
