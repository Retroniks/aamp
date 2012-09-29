// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// File: smartptr.h
//
// Copyright (C) Markus Buretorp
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

#pragma once

#include <framework/base/base.h>

template <class T> class FWeakPtr;

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Class:		FReferenceCount
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
class FReferenceCount
{
public:
	FReferenceCount() : m_UseCount(1), m_WeakCount(0) { }

	// Hard reference count
	int16 m_UseCount;
	// Weak reference count
	int16 m_WeakCount;
};

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Class:		FSharedPtr
// Description: Reference counted pointer with ownership
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
template <class T>
class FSharedPtr
{
	friend class FWeakPtr<T>;
	template <typename T2> friend class FSharedPtr;

public:
	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	// Function:	FSharedPtr
	// Description: N/A
	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	F_FORCEINLINE FSharedPtr() : m_pPtr(nullptr), m_pRefCount(nullptr)
	{
	}

	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	// Function:	FSharedPtr
	// Description: N/A
	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	F_FORCEINLINE explicit FSharedPtr(T* p) : m_pPtr(p), m_pRefCount(FNew FReferenceCount)
	{
		F_ASSERT(p != nullptr);
	}

	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	// Function:	FSharedPtr
	// Description: N/A
	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	F_FORCEINLINE explicit FSharedPtr(T* p, FReferenceCount* pRefCount) : m_pPtr(p), m_pRefCount(pRefCount)
	{
		F_ASSERT(m_pPtr && m_pRefCount);
		F_ASSERT(m_pRefCount->m_UseCount > 0);
		m_pRefCount->m_UseCount++;
	}

	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	// Function:	FSharedPtr
	// Description: N/A
	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	FSharedPtr(const FSharedPtr<T>& p) : m_pPtr(nullptr), m_pRefCount(nullptr)
	{
		if (p)
		{
			m_pPtr = p.m_pPtr;
			m_pRefCount = p.m_pRefCount;
			m_pRefCount->m_UseCount++;
		}
	}

	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	// Function:	FSharedPtr
	// Description: Copy-construct with type checks for FClass objects
	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	template <typename T2>
	FSharedPtr(const FSharedPtr<T2>& p) : m_pPtr(nullptr), m_pRefCount(nullptr)
	{
		if (p.m_pPtr && p.m_pRefCount)
		{
			m_pPtr = p.m_pPtr->template SafeCast<T>();
			m_pRefCount = p.m_pRefCount;
			m_pRefCount->m_UseCount++;
		}
	}

	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	// Function:	~FSharedPtr
	// Description: N/A
	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	~FSharedPtr()
	{
		Reset();
	}

	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	// Function:	Reset
	// Description: N/A
	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	void Reset(T* pPtr = nullptr)
	{
		if (m_pRefCount)
		{
			F_ASSERT(m_pRefCount->m_UseCount > 0 && m_pRefCount->m_WeakCount >= 0);

			// Delete object if this is the only reference to it
			if (m_pRefCount->m_UseCount <= 1)
				F_SAFEDELETE(m_pPtr);

			// Delete reference count object if this is the last smart pointer object
			if (--m_pRefCount->m_UseCount == 0 && m_pRefCount->m_WeakCount == 0)
				F_SAFEDELETE(m_pRefCount);
		}

		m_pPtr = nullptr;
		m_pRefCount = nullptr;

		if (pPtr != nullptr)
			*this = FSharedPtr<T>(pPtr);
	}

	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	// Function:	operator =
	// Description: N/A
	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	FSharedPtr<T>& operator = (const FSharedPtr<T>& p)
	{
		Reset();

		m_pPtr = p.m_pPtr;
		m_pRefCount = p.m_pRefCount;

		if (m_pRefCount)
		{
			F_ASSERT(m_pRefCount->m_UseCount > 0);
			m_pRefCount->m_UseCount++;
		}

		return *this;
	}

	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	// Function:	GetUseCount
	// Description: N/A
	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	int GetUseCount() const
	{
		if (m_pPtr == nullptr || m_pRefCount == nullptr)
			return 0;

		F_ASSERT(m_pRefCount->m_UseCount > 0 && m_pRefCount->m_WeakCount >= 0);
		return m_pRefCount->m_UseCount;
	}

	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	// Function:	StaticCast
	// Description: N/A
	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	template <typename T2>
	FSharedPtr<T2> StaticCast() const
	{
		if (m_pPtr && m_pRefCount && m_pRefCount->m_UseCount > 0)
			return FSharedPtr<T2>(static_cast<T2*>(m_pPtr), m_pRefCount);
		else
			return FSharedPtr<T2>();
	}

	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	// Function:	DynamicCast
	// Description: N/A
	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	template <typename T2>
	FSharedPtr<T2> DynamicCast() const
	{
		if (m_pPtr && m_pRefCount && m_pRefCount->m_UseCount > 0)
		{
			T2* pPtr = m_pPtr->template DynamicCast<T2>();
			if (pPtr)
				return FSharedPtr<T2>(pPtr, m_pRefCount);
		}
		return FSharedPtr<T2>();
	}

	F_FORCEINLINE T&	operator * ()							const	{ return *m_pPtr; }
	F_FORCEINLINE T* 	operator -> ()							const 	{ F_ASSERT(m_pPtr); return m_pPtr; }
	F_FORCEINLINE bool 	operator <  (const FWeakPtr<T>& o)		const 	{ return m_pPtr < o.m_pPtr; }
	F_FORCEINLINE bool 	operator == (const FWeakPtr<T>& o)		const 	{ return m_pPtr == o.m_pPtr; }
	F_FORCEINLINE bool 	operator != (const FWeakPtr<T>& o)		const 	{ return m_pPtr != o.m_pPtr; }
	F_FORCEINLINE bool 	operator <  (const FSharedPtr<T>& o)	const 	{ return m_pPtr < o.m_pPtr; }
	F_FORCEINLINE bool 	operator == (const FSharedPtr<T>& o)	const 	{ return m_pPtr == o.m_pPtr; }
	F_FORCEINLINE bool 	operator != (const FSharedPtr<T>& o)	const 	{ return m_pPtr != o.m_pPtr; }
	F_FORCEINLINE operator T* ()								const	{ if(m_pPtr) { F_ASSERT(m_pRefCount && GetUseCount() > 0); } return m_pPtr; }

private:
	T* m_pPtr;
	FReferenceCount* m_pRefCount;
};

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Class:		FWeakPtr
// Description: Reference counted pointer without ownership
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
template <class T>
class FWeakPtr
{
	friend class FSharedPtr<T>;

public:
	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	// Function:	FWeakPtr
	// Description: N/A
	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	F_FORCEINLINE FWeakPtr() : m_pPtr(nullptr), m_pRefCount(nullptr)
	{
	}

	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	// Function:	FWeakPtr
	// Description: N/A
	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	FWeakPtr(const FWeakPtr<T>& p) : m_pPtr(nullptr), m_pRefCount(nullptr)
	{
		if (p.Lock() != nullptr)
		{
			m_pPtr = p.m_pPtr;
			m_pRefCount = p.m_pRefCount;
			m_pRefCount->m_WeakCount++;
		}
	}

	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	// Function:	FWeakPtr
	// Description: N/A
	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	template <typename T2>
	FWeakPtr(const FWeakPtr<T2>& p) : m_pPtr(nullptr), m_pRefCount(nullptr)
	{
		FSharedPtr<T> p2 = p.Lock();

		if (p2)
		{
			m_pPtr = p2.m_pPtr;
			m_pRefCount = p2.m_pRefCount;
			m_pRefCount->m_WeakCount++;
		}
	}

	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	// Function:	FWeakPtr
	// Description: N/A
	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	FWeakPtr(const FSharedPtr<T>& p) : m_pPtr(nullptr), m_pRefCount(nullptr)
	{
		if (p)
		{
			m_pPtr = p.m_pPtr;
			m_pRefCount = p.m_pRefCount;
			m_pRefCount->m_WeakCount++;
		}
	}

	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	// Function:	FWeakPtr
	// Description: N/A
	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	template <typename T2>
	FWeakPtr(const FSharedPtr<T2>& p) : m_pPtr(nullptr), m_pRefCount(nullptr)
	{
		FSharedPtr<T> p2 = p;

		if (p2)
		{
			m_pPtr = p2.m_pPtr;
			m_pRefCount = p2.m_pRefCount;
			m_pRefCount->m_WeakCount++;
		}
	}

	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	// Function:	~FWeakPtr
	// Description: N/A
	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	~FWeakPtr()
	{
		Reset();
	}

	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	// Function:	Reset
	// Description: N/A
	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	void Reset()
	{
		if (m_pRefCount)
		{
			F_ASSERT(m_pRefCount->m_UseCount >= 0 && m_pRefCount->m_WeakCount > 0);

			// Delete reference count object if this is the last smart pointer object
			if (--m_pRefCount->m_WeakCount == 0 && m_pRefCount->m_UseCount == 0)
				F_SAFEDELETE(m_pRefCount);
		}

		m_pPtr = nullptr;
		m_pRefCount = nullptr;
	}

	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	// Function:	Lock
	// Description: N/A
	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	FSharedPtr<T> Lock() const
	{
		bool bExpired = m_pPtr == nullptr || m_pRefCount == nullptr || m_pRefCount->m_UseCount == 0;

		if (bExpired)
			return FSharedPtr<T>();
		else
			return FSharedPtr<T>(m_pPtr, m_pRefCount);
	}

	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	// Function:	StaticCast
	// Description: N/A
	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	template <typename T2>
	FWeakPtr<T2> StaticCast() const
	{
		return Lock().StaticCast<T2>();
	}

	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	// Function:	operator =
	// Description: N/A
	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	FWeakPtr<T>& operator = (const FWeakPtr<T>& w)
	{
		Reset();

		if (w.Lock())
		{
			m_pPtr = w.m_pPtr;
			m_pRefCount = w.m_pRefCount;

			F_ASSERT(m_pRefCount->m_UseCount > 0);
			m_pRefCount->m_WeakCount++;
		}

		return *this;
	}

	F_FORCEINLINE bool	operator == (const FWeakPtr<T>& o)		const 	{ return m_pPtr == o.m_pPtr && !IsExpired(); }
	F_FORCEINLINE bool	operator != (const FWeakPtr<T>& o)		const 	{ return m_pPtr != o.m_pPtr ||  IsExpired(); }
	F_FORCEINLINE bool	operator == (const FSharedPtr<T>& o)	const 	{ return m_pPtr == o.m_pPtr && !IsExpired(); }
	F_FORCEINLINE bool	operator != (const FSharedPtr<T>& o)	const 	{ return m_pPtr != o.m_pPtr ||  IsExpired(); }

private:
	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	// Function:	IsExpired
	// Description: N/A
	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	bool IsExpired() const
	{
		if (m_pPtr == nullptr || m_pRefCount == nullptr)
			return true;

		return m_pRefCount->m_UseCount == 0;
	}

	T* m_pPtr;
	FReferenceCount* m_pRefCount;
};

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Class:		FScopePtr
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
template <typename T>
class FScopePtr
{
public:
	FScopePtr() : m_pPtr(nullptr)						{ }
	FScopePtr(T* p) : m_pPtr(p)						{ }
	~FScopePtr()							 		{ delete m_pPtr; }

	void Reset(T* p = nullptr)							{ delete m_pPtr; m_pPtr = p; }

	F_FORCEINLINE T& operator * ()					{ return *m_pPtr; }
	F_FORCEINLINE T* operator -> ()					{ return m_pPtr; }
	F_FORCEINLINE const T* operator -> ()	const	{ return m_pPtr; }
	F_FORCEINLINE const T& operator * ()	const 	{ return *m_pPtr; }

	F_FORCEINLINE operator T* ()					{ return m_pPtr; }
	F_FORCEINLINE operator const T* ()		const	{ return m_pPtr; }

private:
	FScopePtr(const FScopePtr<T>&) { }
	FScopePtr<T>& operator = (const FScopePtr<T>& w) { return *this; }

	T* m_pPtr;
};
