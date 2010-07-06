// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// File: smartptr.h
//
// Copyright (C) Markus Buretorp
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

#ifndef FRAMEWORK_SMARTPTR_H
#define FRAMEWORK_SMARTPTR_H

#include "base.h"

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
	F_FORCEINLINE FSharedPtr() : m_pPtr(0x0), m_pRefCount(0x0)
	{
	}

	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	// Function:	FSharedPtr
	// Description: N/A
	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	F_FORCEINLINE explicit FSharedPtr(T* p) : m_pPtr(p), m_pRefCount(FNew FReferenceCount)
	{
		F_ASSERT(p != 0x0);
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
	F_FORCEINLINE explicit FSharedPtr(const FWeakPtr<T> &w) : m_pPtr(w.m_pPtr), m_pRefCount(w.m_pRefCount)
	{
		F_ASSERT(m_pPtr && m_pRefCount);
		F_ASSERT(m_pRefCount->m_UseCount > 0);
		m_pRefCount->m_UseCount++;
	}

	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	// Function:	FSharedPtr
	// Description: N/A
	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	F_FORCEINLINE FSharedPtr(const FSharedPtr<T> &p) : m_pPtr(0x0), m_pRefCount(0x0)
	{
		if (p.IsValidPtr())
		{
			m_pPtr = p.m_pPtr;
			m_pRefCount = p.m_pRefCount;
			m_pRefCount->m_UseCount++;
		}
	}

	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	// Function:	FSharedPtr
	// Description: Copy-construct with Class checks
	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	template <typename T2>
	F_FORCEINLINE FSharedPtr(const FSharedPtr<T2> &p) : m_pPtr(0x0), m_pRefCount(0x0)
	{
		if (p.m_pPtr && p.m_pRefCount)
		{
			F_ASSERT2(T::RTC_IsClass<T>(p.m_pPtr), "Illegal pointer cast");
			m_pPtr = static_cast<T*>(p.m_pPtr);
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
	void Reset(T* pPtr = 0x0)
	{
		if (m_pRefCount)
		{
			F_ASSERT(m_pRefCount->m_UseCount > 0 && m_pRefCount->m_WeakCount >= 0);

			if (--m_pRefCount->m_UseCount == 0)
			{
				m_pRefCount->m_UseCount = 1;
				F_SAFEDELETE(m_pPtr);
				m_pRefCount->m_UseCount = 0;
			}

			if (m_pRefCount->m_UseCount == 0 && m_pRefCount->m_WeakCount == 0)
				F_SAFEDELETE(m_pRefCount);
		}

		m_pPtr = 0x0;
		m_pRefCount = 0x0;

		if (pPtr != 0x0)
			*this = FSharedPtr<T>(pPtr);
	}

	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	// Function:	operator =
	// Description: N/A
	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	FSharedPtr<T>& operator = (const FSharedPtr<T> &p)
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
		if (m_pPtr == 0x0 || m_pRefCount == 0x0)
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

	F_FORCEINLINE bool	IsNullPtr()								const	{ return m_pPtr == 0x0 || GetUseCount() == 0; }
	F_FORCEINLINE bool	IsValidPtr()							const	{ return m_pPtr != 0x0 && GetUseCount() > 0; }
	F_FORCEINLINE T*	GetPtr()								const 	{ return m_pPtr; }
	F_FORCEINLINE T&	operator * ()							const	{ return *m_pPtr; }
	F_FORCEINLINE T* 	operator -> ()							const 	{ return m_pPtr; }
	F_FORCEINLINE bool 	operator <  (const FWeakPtr<T>& o)		const 	{ return m_pPtr < o.m_pPtr; }
	F_FORCEINLINE bool 	operator == (const FWeakPtr<T>& o)		const 	{ return m_pPtr == o.m_pPtr && GetUseCount() > 0; }
	F_FORCEINLINE bool 	operator != (const FWeakPtr<T>& o)		const 	{ return m_pPtr != o.m_pPtr || GetUseCount() == 0; }
	F_FORCEINLINE bool 	operator <  (const FSharedPtr<T>& o)	const 	{ return m_pPtr < o.m_pPtr; }
	F_FORCEINLINE bool 	operator == (const FSharedPtr<T>& o)	const 	{ return m_pPtr == o.m_pPtr && GetUseCount() > 0; }
	F_FORCEINLINE bool 	operator != (const FSharedPtr<T>& o)	const 	{ return m_pPtr != o.m_pPtr || GetUseCount() == 0; }
	F_FORCEINLINE operator T* ()										{ return m_pPtr; }
	F_FORCEINLINE operator const T* ()							const	{ return m_pPtr; }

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
	F_FORCEINLINE FWeakPtr() : m_pPtr(0x0), m_pRefCount(0x0)
	{
	}

	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	// Function:	FWeakPtr
	// Description: N/A
	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	F_FORCEINLINE FWeakPtr(const FWeakPtr<T> &p) : m_pPtr(0x0), m_pRefCount(0x0)
	{
		if (p.IsValidPtr())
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
	F_FORCEINLINE FWeakPtr(const FWeakPtr<T2> &p) : m_pPtr(0x0), m_pRefCount(0x0)
	{
		FSharedPtr<T> p2 = p.Lock();

		if (p2.IsValidPtr())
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
	F_FORCEINLINE FWeakPtr(const FSharedPtr<T> &p) : m_pPtr(0x0), m_pRefCount(0x0)
	{
		if (p.IsValidPtr())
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
	F_FORCEINLINE FWeakPtr(const FSharedPtr<T2> &p) : m_pPtr(0x0), m_pRefCount(0x0)
	{
		FSharedPtr<T> p2 = p;

		if (p2.IsValidPtr())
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

			if (--m_pRefCount->m_WeakCount == 0 && m_pRefCount->m_UseCount == 0)
				F_SAFEDELETE(m_pRefCount);
		}

		m_pPtr = 0x0;
		m_pRefCount = 0x0;
	}

	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	// Function:	Lock
	// Description: N/A
	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	F_FORCEINLINE FSharedPtr<T> Lock() const
	{
		if (Expired())
			return FSharedPtr<T>();
		else
			return FSharedPtr<T>(*this);
	}

	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	// Function:	Expired
	// Description: N/A
	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	bool Expired() const
	{
		if (m_pPtr == 0x0 || m_pRefCount == 0x0)
			return true;

		return m_pRefCount->m_UseCount == 0;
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
	FWeakPtr<T>& operator = (const FWeakPtr<T> &w)
	{
		Reset();

		if (!w.Expired())
		{
			m_pPtr = w.m_pPtr;
			m_pRefCount = w.m_pRefCount;

			F_ASSERT(m_pRefCount->m_UseCount > 0);
			m_pRefCount->m_WeakCount++;
		}

		return *this;
	}

	F_FORCEINLINE bool	IsNullPtr()								const	{ return m_pPtr == 0x0 || Expired(); }
	F_FORCEINLINE bool	IsValidPtr()							const	{ return m_pPtr != 0x0 && !Expired(); }
	F_FORCEINLINE bool	operator == (const FWeakPtr<T>& o)		const 	{ return m_pPtr == o.m_pPtr && !Expired(); }
	F_FORCEINLINE bool	operator != (const FWeakPtr<T>& o)		const 	{ return m_pPtr != o.m_pPtr ||  Expired(); }
	F_FORCEINLINE bool	operator == (const FSharedPtr<T>& o)	const 	{ return m_pPtr == o.m_pPtr && !Expired(); }
	F_FORCEINLINE bool	operator != (const FSharedPtr<T>& o)	const 	{ return m_pPtr != o.m_pPtr ||  Expired(); }

private:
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
	FScopePtr() : m_pPtr(0x0)						{ }
	FScopePtr(T* p) : m_pPtr(p)						{ }
	~FScopePtr() 									{ delete m_pPtr; }

	void Reset(T* p = 0x0)							{ delete m_pPtr; m_pPtr = p; }

	F_FORCEINLINE bool IsNullPtr()			const	{ return m_pPtr == 0x0; }
	F_FORCEINLINE bool IsValidPtr()			const	{ return m_pPtr != 0x0; }

	F_FORCEINLINE T* GetPtr()		 				{ return m_pPtr; }
	F_FORCEINLINE T& operator * ()					{ return *m_pPtr; }
	F_FORCEINLINE T* operator -> ()					{ return m_pPtr; }
	F_FORCEINLINE const T* GetPtr()			const 	{ return m_pPtr; }
	F_FORCEINLINE const T* operator -> ()	const	{ return m_pPtr; }
	F_FORCEINLINE const T& operator * ()	const 	{ return *m_pPtr; }

	F_FORCEINLINE operator T* ()					{ return m_pPtr; }
	F_FORCEINLINE operator const T* ()		const	{ return m_pPtr; }

private:
	FScopePtr(const FScopePtr<T> &) { }
	FScopePtr<T>& operator = (const FScopePtr<T> &w) { return *this; }

	T* m_pPtr;
};

#endif
