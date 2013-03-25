// ----------------------------------------------------------------
// File: smartptr.h
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#pragma once

#include <framework/base/base.h>

#ifdef F_CONFIG_DEBUG
//#	define F_SMARTPTR_VERIFY_THREAD
#endif

template <class T> class FWeakPtr;

// ----------------------------------------------------------------
// Class:		FReferenceCount
// Description: N/A
// ----------------------------------------------------------------
class FReferenceCount
{
public:
	// ----------------------------------------------------------------
	// Function:	FReferenceCount
	// Description: N/A
	// ----------------------------------------------------------------
	FReferenceCount() : m_Strong(1), m_Weak(0)
	{
		InitVerifyThread();
	}

	// ----------------------------------------------------------------
	// Function:	AddWeakReference
	// Description: N/A
	// ----------------------------------------------------------------
	void AddWeakReference()
	{
		VerifyThread();
		m_Weak++;
	}

	// ----------------------------------------------------------------
	// Function:	AddStrongReference
	// Description: N/A
	// ----------------------------------------------------------------
	void AddStrongReference()
	{
		VerifyThread();
		m_Strong++;
	}

	// ----------------------------------------------------------------
	// Function:	RemoveWeakReference
	// Description: N/A
	// ----------------------------------------------------------------
	void RemoveWeakReference()
	{
		VerifyThread();
		m_Weak--;
	}

	// ----------------------------------------------------------------
	// Function:	RemoveStrongReference
	// Description: N/A
	// ----------------------------------------------------------------
	void RemoveStrongReference()
	{
		VerifyThread();
		m_Strong--;
	}

#ifdef F_SMARTPTR_VERIFY_THREAD
	void InitVerifyThread();
	void VerifyThread();
	int m_ThreadID;
#else
	void InitVerifyThread() { }
	void VerifyThread() { }
#endif

	// Strong reference count
	int16 m_Strong;
	// Weak reference count
	int16 m_Weak;
};

// ----------------------------------------------------------------
// Class:		FSharedPtr
// Description: Reference counted pointer with ownership
// ----------------------------------------------------------------
template <class T>
class FSharedPtr
{
	friend class FWeakPtr<T>;
	template <typename T2> friend class FSharedPtr;

public:
	// ----------------------------------------------------------------
	// Function:	FSharedPtr
	// Description: N/A
	// ----------------------------------------------------------------
	F_FORCEINLINE FSharedPtr() : m_pPtr(nullptr), m_pRefCount(nullptr)
	{
	}

	// ----------------------------------------------------------------
	// Function:	FSharedPtr
	// Description: N/A
	// ----------------------------------------------------------------
	F_FORCEINLINE explicit FSharedPtr(T* p) : m_pPtr(p), m_pRefCount(FNew FReferenceCount)
	{
		F_ASSERT(p != nullptr);
	}

	// ----------------------------------------------------------------
	// Function:	FSharedPtr
	// Description: N/A
	// ----------------------------------------------------------------
	F_FORCEINLINE explicit FSharedPtr(T* p, FReferenceCount* pRefCount) : m_pPtr(p), m_pRefCount(pRefCount)
	{
		F_ASSERT(m_pPtr && m_pRefCount);
		F_ASSERT(m_pRefCount->m_Strong > 0);
		m_pRefCount->AddStrongReference();
	}

	// ----------------------------------------------------------------
	// Function:	FSharedPtr
	// Description: N/A
	// ----------------------------------------------------------------
	FSharedPtr(const FSharedPtr<T>& p) : m_pPtr(nullptr), m_pRefCount(nullptr)
	{
		if (p)
		{
			m_pPtr = p.m_pPtr;
			m_pRefCount = p.m_pRefCount;
			m_pRefCount->AddStrongReference();
		}
	}

	// ----------------------------------------------------------------
	// Function:	FSharedPtr
	// Description: Copy-construct with type checks for FClass objects
	// ----------------------------------------------------------------
	template <typename T2>
	FSharedPtr(const FSharedPtr<T2>& p) : m_pPtr(nullptr), m_pRefCount(nullptr)
	{
		if (p.m_pPtr && p.m_pRefCount)
		{
			m_pPtr = safe_cast<T>(p.m_pPtr);
			m_pRefCount = p.m_pRefCount;
			m_pRefCount->AddStrongReference();
		}
	}

	// ----------------------------------------------------------------
	// Function:	~FSharedPtr
	// Description: N/A
	// ----------------------------------------------------------------
	~FSharedPtr()
	{
		Reset();
	}

	// ----------------------------------------------------------------
	// Function:	Reset
	// Description: N/A
	// ----------------------------------------------------------------
	void Reset(T* pPtr = nullptr)
	{
		if (m_pRefCount)
		{
			F_ASSERT(m_pRefCount->m_Strong > 0 && m_pRefCount->m_Weak >= 0);

			// Delete object if this is the only reference to it
			if (m_pRefCount->m_Strong <= 1)
				F_SAFEDELETE(m_pPtr);

			m_pRefCount->RemoveStrongReference();

			// Delete reference count object if this is the last smart pointer object
			if (m_pRefCount->m_Strong == 0 && m_pRefCount->m_Weak == 0)
				F_SAFEDELETE(m_pRefCount);
		}

		m_pPtr = nullptr;
		m_pRefCount = nullptr;

		if (pPtr != nullptr)
			*this = FSharedPtr<T>(pPtr);
	}

	// ----------------------------------------------------------------
	// Function:	operator =
	// Description: N/A
	// ----------------------------------------------------------------
	FSharedPtr<T>& operator = (const FSharedPtr<T>& p)
	{
		Reset();

		m_pPtr = p.m_pPtr;
		m_pRefCount = p.m_pRefCount;

		if (m_pRefCount)
		{
			F_ASSERT(m_pRefCount->m_Strong > 0);
			m_pRefCount->AddStrongReference();
		}

		return *this;
	}

	// ----------------------------------------------------------------
	// Function:	GetStrongRefCount
	// Description: N/A
	// ----------------------------------------------------------------
	int GetStrongRefCount() const
	{
		if (m_pPtr == nullptr || m_pRefCount == nullptr)
			return 0;

		F_ASSERT(m_pRefCount->m_Strong > 0 && m_pRefCount->m_Weak >= 0);
		return m_pRefCount->m_Strong;
	}

	// ----------------------------------------------------------------
	// Function:	StaticCast
	// Description: N/A
	// ----------------------------------------------------------------
	template <typename T2>
	FSharedPtr<T2> StaticCast() const
	{
		if (m_pPtr && m_pRefCount && m_pRefCount->m_Strong > 0)
			return FSharedPtr<T2>(static_cast<T2*>(m_pPtr), m_pRefCount);
		else
			return FSharedPtr<T2>();
	}

	// ----------------------------------------------------------------
	// Function:	DynamicCast
	// Description: N/A
	// ----------------------------------------------------------------
	template <typename T2>
	FSharedPtr<T2> DynamicCast() const
	{
		if (m_pPtr && m_pRefCount && m_pRefCount->m_Strong > 0)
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
	F_FORCEINLINE operator T* ()								const	{ if(m_pPtr) { F_ASSERT(m_pRefCount && GetStrongRefCount() > 0); } return m_pPtr; }

private:
	template <typename T0, typename T1>	friend FSharedPtr<T0> safe_cast(const FSharedPtr<T1>&);

	T* m_pPtr;
	FReferenceCount* m_pRefCount;
};

// ----------------------------------------------------------------
// Class:		FWeakPtr
// Description: Reference counted pointer without ownership
// ----------------------------------------------------------------
template <class T>
class FWeakPtr
{
	friend class FSharedPtr<T>;

public:
	// ----------------------------------------------------------------
	// Function:	FWeakPtr
	// Description: N/A
	// ----------------------------------------------------------------
	F_FORCEINLINE FWeakPtr() : m_pPtr(nullptr), m_pRefCount(nullptr)
	{
	}

	// ----------------------------------------------------------------
	// Function:	FWeakPtr
	// Description: N/A
	// ----------------------------------------------------------------
	FWeakPtr(const FWeakPtr<T>& p) : m_pPtr(nullptr), m_pRefCount(nullptr)
	{
		if (p.Lock() != nullptr)
		{
			m_pPtr = p.m_pPtr;
			m_pRefCount = p.m_pRefCount;
			m_pRefCount->AddWeakReference();
		}
	}

	// ----------------------------------------------------------------
	// Function:	FWeakPtr
	// Description: N/A
	// ----------------------------------------------------------------
	template <typename T2>
	FWeakPtr(const FWeakPtr<T2>& p) : m_pPtr(nullptr), m_pRefCount(nullptr)
	{
		FSharedPtr<T> p2 = p.Lock();

		if (p2)
		{
			m_pPtr = p2.m_pPtr;
			m_pRefCount = p2.m_pRefCount;
			m_pRefCount->AddWeakReference();
		}
	}

	// ----------------------------------------------------------------
	// Function:	FWeakPtr
	// Description: N/A
	// ----------------------------------------------------------------
	FWeakPtr(const FSharedPtr<T>& p) : m_pPtr(nullptr), m_pRefCount(nullptr)
	{
		if (p)
		{
			m_pPtr = p.m_pPtr;
			m_pRefCount = p.m_pRefCount;
			m_pRefCount->AddWeakReference();
		}
	}

	// ----------------------------------------------------------------
	// Function:	FWeakPtr
	// Description: N/A
	// ----------------------------------------------------------------
	template <typename T2>
	FWeakPtr(const FSharedPtr<T2>& p) : m_pPtr(nullptr), m_pRefCount(nullptr)
	{
		FSharedPtr<T> p2 = p;

		if (p2)
		{
			m_pPtr = p2.m_pPtr;
			m_pRefCount = p2.m_pRefCount;
			m_pRefCount->AddWeakReference();
		}
	}

	// ----------------------------------------------------------------
	// Function:	~FWeakPtr
	// Description: N/A
	// ----------------------------------------------------------------
	~FWeakPtr()
	{
		Reset();
	}

	// ----------------------------------------------------------------
	// Function:	Reset
	// Description: N/A
	// ----------------------------------------------------------------
	void Reset()
	{
		if (m_pRefCount)
		{
			F_ASSERT(m_pRefCount->m_Strong >= 0 && m_pRefCount->m_Weak > 0);

			m_pRefCount->RemoveWeakReference();

			// Delete reference count object if this is the last smart pointer object
			if (m_pRefCount->m_Weak == 0 && m_pRefCount->m_Strong == 0)
				F_SAFEDELETE(m_pRefCount);
		}

		m_pPtr = nullptr;
		m_pRefCount = nullptr;
	}

	// ----------------------------------------------------------------
	// Function:	Lock
	// Description: N/A
	// ----------------------------------------------------------------
	FSharedPtr<T> Lock() const
	{
		bool bExpired = m_pPtr == nullptr || m_pRefCount == nullptr || m_pRefCount->m_Strong == 0;

		if (bExpired)
			return FSharedPtr<T>();
		else
			return FSharedPtr<T>(m_pPtr, m_pRefCount);
	}

	// ----------------------------------------------------------------
	// Function:	operator =
	// Description: N/A
	// ----------------------------------------------------------------
	FWeakPtr<T>& operator = (const FWeakPtr<T>& w)
	{
		Reset();

		if (w.Lock())
		{
			m_pPtr = w.m_pPtr;
			m_pRefCount = w.m_pRefCount;

			F_ASSERT(m_pRefCount->m_Strong > 0);
			m_pRefCount->AddWeakReference();
		}

		return *this;
	}

	F_FORCEINLINE bool	operator == (const FWeakPtr<T>& o)		const 	{ return m_pPtr == o.m_pPtr && !IsExpired(); }
	F_FORCEINLINE bool	operator != (const FWeakPtr<T>& o)		const 	{ return m_pPtr != o.m_pPtr ||  IsExpired(); }
	F_FORCEINLINE bool	operator == (const FSharedPtr<T>& o)	const 	{ return m_pPtr == o.m_pPtr && !IsExpired(); }
	F_FORCEINLINE bool	operator != (const FSharedPtr<T>& o)	const 	{ return m_pPtr != o.m_pPtr ||  IsExpired(); }

private:
	// ----------------------------------------------------------------
	// Function:	IsExpired
	// Description: N/A
	// ----------------------------------------------------------------
	bool IsExpired() const
	{
		if (m_pPtr == nullptr || m_pRefCount == nullptr)
			return true;

		return m_pRefCount->m_Strong == 0;
	}

	T* m_pPtr;
	FReferenceCount* m_pRefCount;
};

// ----------------------------------------------------------------
// Class:		FScopePtr
// Description: N/A
// ----------------------------------------------------------------
template <typename T>
class FScopePtr
{
public:
	FScopePtr() : m_pPtr(nullptr) { }
	FScopePtr(T* p) : m_pPtr(p) { }
	~FScopePtr() { delete m_pPtr; }

	void Reset(T* p = nullptr) { delete m_pPtr; m_pPtr = p; }

	F_FORCEINLINE T& operator * () { return *m_pPtr; }
	F_FORCEINLINE T* operator -> () { return m_pPtr; }
	F_FORCEINLINE const T* operator -> () const { return m_pPtr; }
	F_FORCEINLINE const T& operator * () const { return *m_pPtr; }

	F_FORCEINLINE operator T* () { return m_pPtr; }
	F_FORCEINLINE operator const T* () const { return m_pPtr; }

private:
	FScopePtr(const FScopePtr<T>&) { }
	FScopePtr<T>& operator = (const FScopePtr<T>& w) { return *this; }

	T* m_pPtr;
};

// ----------------------------------------------------------------
// Function:	safe_cast
// Description: N/A
// ----------------------------------------------------------------
template <typename T0, typename T1>
FSharedPtr<T0> safe_cast(const FSharedPtr<T1>& Object)
{
	return FSharedPtr<T0>( safe_cast<T0>(Object.m_pPtr), Object.m_pRefCount );
}
