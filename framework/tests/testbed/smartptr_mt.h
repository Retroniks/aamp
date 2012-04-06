#pragma once

#include <framework/base/base.h>
#include <framework/base/sys/atomic.h>

template <class T> class FWeakPtr2;

FSpinLock M;

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Class:		FReferenceCount2
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
class FReferenceCount2
{
public:
	FReferenceCount2() : m_UseCount(1), m_WeakCount(0) { }

	int32 AddHardReference() { return FAtomicIncrement(m_UseCount); }
	int32 AddWeakReference() { return FAtomicIncrement(m_WeakCount); }

	int32 RemoveHardReference() { return FAtomicDecrement(m_UseCount); }
	int32 RemoveWeakReference() { return FAtomicDecrement(m_WeakCount); }

	int32 GetHardReference() const { return m_UseCount; }
	int32 GetWeakReference() const { return m_WeakCount; }

//private:
	// Hard reference count
	int32 m_UseCount;
	// Weak reference count
	int32 m_WeakCount;
};

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Class:		FSharedPtr2
// Description: Reference counted pointer with ownership
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
template <class T>
class FSharedPtr2
{
	friend class FWeakPtr2<T>;
	template <typename T2> friend class FSharedPtr2;

public:
	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	// Function:	FSharedPtr2
	// Description: N/A
	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	F_FORCEINLINE FSharedPtr2() : m_pPtr(0x0), m_pRefCount(0x0)
	{
	}

	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	// Function:	FSharedPtr2
	// Description: N/A
	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	F_FORCEINLINE explicit FSharedPtr2(T* p) : m_pPtr(p), m_pRefCount(FNew FReferenceCount2)
	{
		F_ASSERT(p != 0x0);
	}

	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	// Function:	FSharedPtr2
	// Description: N/A
	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	F_FORCEINLINE explicit FSharedPtr2(T* p, FReferenceCount2* pRefCount) : m_pPtr(p), m_pRefCount(pRefCount)
	{
		F_ASSERT(m_pPtr && m_pRefCount);
		F_ASSERT(m_pRefCount->m_UseCount > 0);
		m_pRefCount->AddHardReference();
	}

	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	// Function:	FSharedPtr2
	// Description: N/A
	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	F_FORCEINLINE explicit FSharedPtr2(const FWeakPtr2<T>& w) : m_pPtr(w.m_pPtr), m_pRefCount(w.m_pRefCount)
	{
		F_ASSERT(m_pPtr && m_pRefCount);
		F_ASSERT(m_pRefCount->m_UseCount > 0);
		m_pRefCount->AddHardReference();
	}

	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	// Function:	FSharedPtr2
	// Description: N/A
	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	F_FORCEINLINE FSharedPtr2(const FSharedPtr2<T>& p) : m_pPtr(0x0), m_pRefCount(0x0)
	{
		F_SCOPE_LOCK_SPINLOCK(M);
	
		if (p)
		{
			m_pPtr = p.m_pPtr;
			m_pRefCount = p.m_pRefCount;
			m_pRefCount->AddHardReference();
		}
	}

	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	// Function:	FSharedPtr2
	// Description: Copy-construct with type checks for FClass objects
	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	template <typename T2>
	F_FORCEINLINE FSharedPtr2(const FSharedPtr2<T2>& p) : m_pPtr(0x0), m_pRefCount(0x0)
	{
		if (p.m_pPtr && p.m_pRefCount)
		{
			m_pPtr = p.m_pPtr->SafeCast<T>();
			m_pRefCount = p.m_pRefCount;
			m_pRefCount->AddHardReference();
		}
	}

	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	// Function:	~FSharedPtr2
	// Description: N/A
	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	~FSharedPtr2()
	{
		Reset();
	}

	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	// Function:	Reset
	// Description: N/A
	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	void Reset(T* pPtr = 0x0)
	{
		F_SCOPE_LOCK_SPINLOCK(M);

		if (m_pRefCount)
		{
			F_ASSERT(m_pRefCount->m_UseCount > 0 && m_pRefCount->m_WeakCount >= 0);

			int32 OldHardRef = m_pRefCount->RemoveHardReference();

			if (OldHardRef == 1)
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
			*this = FSharedPtr2<T>(pPtr);
	}

	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	// Function:	operator =
	// Description: N/A
	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	FSharedPtr2<T>& operator = (const FSharedPtr2<T>& p)
	{
		Reset();

		m_pPtr = p.m_pPtr;
		m_pRefCount = p.m_pRefCount;

		if (m_pRefCount)
		{
			F_ASSERT(m_pRefCount->m_UseCount > 0);
			m_pRefCount->AddHardReference();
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
	FSharedPtr2<T2> StaticCast() const
	{
		if (m_pPtr && m_pRefCount && m_pRefCount->m_UseCount > 0)
			return FSharedPtr2<T2>(static_cast<T2*>(m_pPtr), m_pRefCount);
		else
			return FSharedPtr2<T2>();
	}

	F_FORCEINLINE T&	operator * ()							const	{ return *m_pPtr; }
	F_FORCEINLINE T* 	operator -> ()							const 	{ return m_pPtr; }
	F_FORCEINLINE bool 	operator <  (const FWeakPtr2<T>& o)		const 	{ return m_pPtr < o.m_pPtr; }
	F_FORCEINLINE bool 	operator == (const FWeakPtr2<T>& o)		const 	{ return m_pPtr == o.m_pPtr && GetUseCount() > 0; }
	F_FORCEINLINE bool 	operator != (const FWeakPtr2<T>& o)		const 	{ return m_pPtr != o.m_pPtr || GetUseCount() == 0; }
	F_FORCEINLINE bool 	operator <  (const FSharedPtr2<T>& o)	const 	{ return m_pPtr < o.m_pPtr; }
	F_FORCEINLINE bool 	operator == (const FSharedPtr2<T>& o)	const 	{ return m_pPtr == o.m_pPtr && GetUseCount() > 0; }
	F_FORCEINLINE bool 	operator != (const FSharedPtr2<T>& o)	const 	{ return m_pPtr != o.m_pPtr || GetUseCount() == 0; }
	F_FORCEINLINE operator T* ()								const	{ /*if(m_pPtr) { F_ASSERT(m_pRefCount && GetUseCount() > 0); }*/ return m_pPtr; }

private:
	T* m_pPtr;
	FReferenceCount2* m_pRefCount;
};

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Class:		FWeakPtr2
// Description: Reference counted pointer without ownership
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
template <class T>
class FWeakPtr2
{
	friend class FSharedPtr2<T>;

public:
	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	// Function:	FWeakPtr2
	// Description: N/A
	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	F_FORCEINLINE FWeakPtr2() : m_pPtr(0x0), m_pRefCount(0x0)
	{
	}

	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	// Function:	FWeakPtr2
	// Description: N/A
	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	F_FORCEINLINE FWeakPtr2(const FWeakPtr2<T>& p) : m_pPtr(0x0), m_pRefCount(0x0)
	{
		if (p.Lock() != 0x0)
		{
			m_pPtr = p.m_pPtr;
			m_pRefCount = p.m_pRefCount;
			m_pRefCount->m_WeakCount++;
		}
	}

	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	// Function:	FWeakPtr2
	// Description: N/A
	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	template <typename T2>
	F_FORCEINLINE FWeakPtr2(const FWeakPtr2<T2>& p) : m_pPtr(0x0), m_pRefCount(0x0)
	{
		FSharedPtr2<T> p2 = p.Lock();

		if (p2)
		{
			m_pPtr = p2.m_pPtr;
			m_pRefCount = p2.m_pRefCount;
			m_pRefCount->m_WeakCount++;
		}
	}

	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	// Function:	FWeakPtr2
	// Description: N/A
	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	F_FORCEINLINE FWeakPtr2(const FSharedPtr2<T>& p) : m_pPtr(0x0), m_pRefCount(0x0)
	{
		if (p)
		{
			m_pPtr = p.m_pPtr;
			m_pRefCount = p.m_pRefCount;
			m_pRefCount->m_WeakCount++;
		}
	}

	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	// Function:	FWeakPtr2
	// Description: N/A
	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	template <typename T2>
	F_FORCEINLINE FWeakPtr2(const FSharedPtr2<T2>& p) : m_pPtr(0x0), m_pRefCount(0x0)
	{
		FSharedPtr2<T> p2 = p;

		if (p2)
		{
			m_pPtr = p2.m_pPtr;
			m_pRefCount = p2.m_pRefCount;
			m_pRefCount->m_WeakCount++;
		}
	}

	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	// Function:	~FWeakPtr2
	// Description: N/A
	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	~FWeakPtr2()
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
	F_FORCEINLINE FSharedPtr2<T> Lock() const
	{
		bool bExpired = m_pPtr == 0x0 || m_pRefCount == 0x0 || m_pRefCount->m_UseCount == 0;

		if (bExpired)
			return FSharedPtr2<T>();
		else
			return FSharedPtr2<T>(*this);
	}

	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	// Function:	StaticCast
	// Description: N/A
	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	template <typename T2>
	FWeakPtr2<T2> StaticCast() const
	{
		return Lock().StaticCast<T2>();
	}

	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	// Function:	operator =
	// Description: N/A
	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	FWeakPtr2<T>& operator = (const FWeakPtr2<T>& w)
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

	F_FORCEINLINE bool	operator == (const FWeakPtr2<T>& o)		const 	{ return m_pPtr == o.m_pPtr && !IsExpired(); }
	F_FORCEINLINE bool	operator != (const FWeakPtr2<T>& o)		const 	{ return m_pPtr != o.m_pPtr ||  IsExpired(); }
	F_FORCEINLINE bool	operator == (const FSharedPtr2<T>& o)	const 	{ return m_pPtr == o.m_pPtr && !IsExpired(); }
	F_FORCEINLINE bool	operator != (const FSharedPtr2<T>& o)	const 	{ return m_pPtr != o.m_pPtr ||  IsExpired(); }

private:
	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	// Function:	IsExpired
	// Description: N/A
	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	bool IsExpired() const
	{
		if (m_pPtr == 0x0 || m_pRefCount == 0x0)
			return true;

		return m_pRefCount->m_UseCount == 0;
	}

	T* m_pPtr;
	FReferenceCount2* m_pRefCount;
};
