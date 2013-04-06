// ----------------------------------------------------------------
// File: smartptr.h
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#pragma once

#include <framework/base/base.h>
#include <framework/base/sys/mutex.h>

template <class T> class FWeakPtr;

#define IMPL 1
#if IMPL == 0
#include <atomic>
// ----------------------------------------------------------------
// Class:		FReferenceCount
// Description: N/A
// ----------------------------------------------------------------
class FReferenceCount
{
public:
	FReferenceCount() : m_Hard(0), m_Weak(0) { }

	// Increments weak reference count and returns the new value
	F_FORCEINLINE int16 IncrementWeak() { return ++m_Weak; }
	// Increments hard reference count and returns the new value
	F_FORCEINLINE int16 IncrementHard() { return ++m_Hard; }
	// Decrements weak reference count and returns the new value
	F_FORCEINLINE int16 DecrementWeak() { F_ASSERT(m_Weak > 0); return --m_Weak; }
	// Decrements hard reference count and returns the new value
	F_FORCEINLINE int16 DecrementHard() { F_ASSERT(m_Hard > 0); return --m_Hard; }
	// Returns the number of weak references
	F_FORCEINLINE int16 GetWeakCount() { return m_Weak; }
	// Returns the number of hard references
	F_FORCEINLINE int16 GetHardCount() { return m_Hard; }

private:
	// Hard reference count
	std::atomic<int16> m_Hard;
	// Weak reference count
	std::atomic<int16> m_Weak;
};
#elif IMPL == 1
// ----------------------------------------------------------------
// Class:		FReferenceCount
// Description: N/A
// ----------------------------------------------------------------
class FReferenceCount
{
public:
	FReferenceCount() : m_Hard(0), m_Weak(0) { }

	// Increments weak reference count and returns the new value
	F_FORCEINLINE int16 IncrementWeak() { return (int16)FAtomicIncrement(m_Weak); }
	// Increments hard reference count and returns the new value
	F_FORCEINLINE int16 IncrementHard() { return (int16)FAtomicIncrement(m_Hard); }
	// Decrements weak reference count and returns the new value
	F_FORCEINLINE int16 DecrementWeak() { F_ASSERT(m_Weak > 0); return (int16)FAtomicDecrement(m_Weak); }
	// Decrements hard reference count and returns the new value
	F_FORCEINLINE int16 DecrementHard() { F_ASSERT(m_Hard > 0); return (int16)FAtomicDecrement(m_Hard); }
	// Returns the number of weak references
	F_FORCEINLINE int16 GetWeakCount() { return (int16)m_Weak; }
	// Returns the number of hard references
	F_FORCEINLINE int16 GetHardCount() { return (int16)m_Hard; }

private:
	// Hard reference count
	int32 m_Hard;
	// Weak reference count
	int32 m_Weak;
};
#elif IMPL == 2
#pragma pack(push, 1)
// ----------------------------------------------------------------
// Class:		FReferenceCount
// Description: N/A
// ----------------------------------------------------------------
class FReferenceCount
{
public:
	FReferenceCount() : m_Hard(0), m_Weak(0) { }

	// Increments weak reference count and returns the new value
	F_FORCEINLINE int16 IncrementWeak() { return ++m_Weak; }
	// Increments hard reference count and returns the new value
	F_FORCEINLINE int16 IncrementHard() { return ++m_Hard; }
	// Decrements weak reference count and returns the new value
	F_FORCEINLINE int16 DecrementWeak() { F_ASSERT(m_Weak > 0); return --m_Weak; }
	// Decrements hard reference count and returns the new value
	F_FORCEINLINE int16 DecrementHard() { F_ASSERT(m_Hard > 0); return --m_Hard; }
	// Returns the number of weak references
	F_FORCEINLINE int16 GetWeakCount() { return m_Weak; }
	// Returns the number of hard references
	F_FORCEINLINE int16 GetHardCount() { return m_Hard; }

private:
	uint8 a;
	// Hard reference count
	int16 m_Hard;
	// Weak reference count
	int16 m_Weak;
};
#pragma pack(pop)
#endif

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
		m_pRefCount->IncrementHard();
	}

	// ----------------------------------------------------------------
	// Function:	FSharedPtr
	// Description: N/A
	// ----------------------------------------------------------------
	F_FORCEINLINE explicit FSharedPtr(T* p, FReferenceCount* pRefCount) : m_pPtr(p), m_pRefCount(pRefCount)
	{
		F_ASSERT(m_pPtr && m_pRefCount);
		F_ASSERT(m_pRefCount->GetHardCount() > 0);
		m_pRefCount->IncrementHard();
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
			m_pRefCount->IncrementHard();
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
			m_pRefCount->IncrementHard();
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
		// Delete object if this is the only reference to it
		if (m_pRefCount && m_pRefCount->DecrementHard() == 0)
		{
			// Delete reference count object if this is the last smart pointer object
			if (m_pRefCount->GetWeakCount() == 0)
				F_SAFEDELETE(m_pRefCount);

			F_SAFEDELETE(m_pPtr);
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
	FSharedPtr<T>& operator = (const FSharedPtr<T>& sp)
	{
		if (m_pRefCount != sp.m_pRefCount)
		{
			if (sp)
				sp.m_pRefCount->IncrementHard();

			Reset();

			m_pPtr = sp.m_pPtr;
			m_pRefCount = sp.m_pRefCount;
		}

		return *this;
	}

	// ----------------------------------------------------------------
	// Function:	GetHardReferenceCount
	// Description: N/A
	// ----------------------------------------------------------------
	int GetHardReferenceCount() const
	{
		if (m_pPtr == nullptr || m_pRefCount == nullptr)
			return 0;

		F_ASSERT(m_pRefCount->GetHardCount() > 0 && m_pRefCount->GetWeakCount() >= 0);
		return m_pRefCount->GetHardCount();
	}

	// ----------------------------------------------------------------
	// Function:	StaticCast
	// Description: N/A
	// ----------------------------------------------------------------
	template <typename T2>
	FSharedPtr<T2> StaticCast() const
	{
		if (m_pPtr && m_pRefCount)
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
		if (m_pPtr && m_pRefCount)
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
	F_FORCEINLINE operator T* ()								const	{ return m_pPtr; }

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
	FWeakPtr(const FWeakPtr<T>& wp) : m_pPtr(nullptr), m_pRefCount(nullptr)
	{
		FSharedPtr<T> sp = wp.Lock();
		if (sp)
		{
			m_pPtr = sp.m_pPtr;
			m_pRefCount = sp.m_pRefCount;
			m_pRefCount->IncrementWeak();
		}
	}

	// ----------------------------------------------------------------
	// Function:	FWeakPtr
	// Description: N/A
	// ----------------------------------------------------------------
	template <typename T2>
	FWeakPtr(const FWeakPtr<T2>& wp) : m_pPtr(nullptr), m_pRefCount(nullptr)
	{
		FSharedPtr<T> sp = wp.Lock();
		if (sp)
		{
			m_pPtr = sp.m_pPtr;
			m_pRefCount = sp.m_pRefCount;
			m_pRefCount->IncrementWeak();
		}
	}

	// ----------------------------------------------------------------
	// Function:	FWeakPtr
	// Description: N/A
	// ----------------------------------------------------------------
	FWeakPtr(const FSharedPtr<T>& sp) : m_pPtr(nullptr), m_pRefCount(nullptr)
	{
		if (sp)
		{
			m_pPtr = sp.m_pPtr;
			m_pRefCount = sp.m_pRefCount;
			m_pRefCount->IncrementWeak();
		}
	}

	// ----------------------------------------------------------------
	// Function:	FWeakPtr
	// Description: N/A
	// ----------------------------------------------------------------
	template <typename T2>
	FWeakPtr(const FSharedPtr<T2>& sp) : m_pPtr(nullptr), m_pRefCount(nullptr)
	{
		FSharedPtr<T> p2 = sp;
		if (p2)
		{
			m_pPtr = p2.m_pPtr;
			m_pRefCount = p2.m_pRefCount;
			m_pRefCount->IncrementWeak();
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
		// Delete reference count object if this is the last smart pointer object
		if (m_pRefCount && m_pRefCount->DecrementWeak() == 0 && m_pRefCount->GetHardCount() == 0)
			F_SAFEDELETE(m_pRefCount);

		m_pPtr = nullptr;
		m_pRefCount = nullptr;
	}

	// ----------------------------------------------------------------
	// Function:	Lock
	// Description: N/A
	// ----------------------------------------------------------------
	FSharedPtr<T> Lock() const
	{
		if (m_pRefCount && m_pRefCount->GetHardCount() > 0)
			return FSharedPtr<T>(m_pPtr, m_pRefCount);
		else
			return FSharedPtr<T>();
	}

	// ----------------------------------------------------------------
	// Function:	operator =
	// Description: N/A
	// ----------------------------------------------------------------
	FWeakPtr<T>& operator = (const FWeakPtr<T>& wp)
	{
		if (m_pRefCount != wp.m_pRefCount)
		{
			Reset();

			FSharedPtr<T> sp = wp.Lock();
			if (sp)
			{
				m_pPtr = sp.m_pPtr;
				m_pRefCount = sp.m_pRefCount;
				m_pRefCount->IncrementWeak();
			}
		}

		return *this;
	}

	F_FORCEINLINE bool	operator == (const FWeakPtr<T>& o) const 	{ return m_pPtr == o.m_pPtr && !IsExpired(); }
	F_FORCEINLINE bool	operator != (const FWeakPtr<T>& o) const 	{ return m_pPtr != o.m_pPtr ||  IsExpired(); }
	F_FORCEINLINE bool	operator == (const FSharedPtr<T>& o) const 	{ return m_pPtr == o.m_pPtr && !IsExpired(); }
	F_FORCEINLINE bool	operator != (const FSharedPtr<T>& o) const 	{ return m_pPtr != o.m_pPtr ||  IsExpired(); }

private:
	// Returns true if pointer is expired
	bool IsExpired() const { return m_pRefCount ? m_pRefCount->GetHardCount() == 0 : true; }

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
