// ----------------------------------------------------------------
// File: sharedptr.h
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#pragma once

#include <framework/base/base.h>
#include "refcount.h"

template <class T> class FWeakPtr;

// ----------------------------------------------------------------
// Class:		FSharedPtr
// Description:	Reference counted pointer with ownership
// ----------------------------------------------------------------
template <class T>
class FSharedPtr
{
	friend class FWeakPtr<T>;
	template <typename T2> friend class FSharedPtr;

public:
	// ----------------------------------------------------------------
	// Function:	FSharedPtr
	// Description:	N/A
	// ----------------------------------------------------------------
	F_INLINE FSharedPtr(decltype(nullptr) = nullptr) : m_pPtr(nullptr), m_pRefCount(nullptr)
	{
	}

	// ----------------------------------------------------------------
	// Function:	FSharedPtr
	// Description:	N/A
	// ----------------------------------------------------------------
	F_INLINE explicit FSharedPtr(T* p) : m_pPtr(p), m_pRefCount(new FReferenceCount<T>(p))
	{
		F_ASSERT(p != nullptr);
	}

	// ----------------------------------------------------------------
	// Function:	FSharedPtr
	// Description:	N/A
	// ----------------------------------------------------------------
	template <typename TDeleter>
	F_INLINE explicit FSharedPtr(T* p, const TDeleter&) : m_pPtr(p), m_pRefCount(new FReferenceCount<T, TDeleter>(p))
	{
		F_ASSERT(p != nullptr);
	}

	// ----------------------------------------------------------------
	// Function:	FSharedPtr
	// Description:	N/A
	// ----------------------------------------------------------------
	FSharedPtr(FSharedPtr<T>&& p) : m_pPtr(p.m_pPtr), m_pRefCount(p.m_pRefCount)
	{
		p.m_pPtr = nullptr;
		p.m_pRefCount = nullptr;
	}

	// ----------------------------------------------------------------
	// Function:	FSharedPtr
	// Description:	N/A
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
	// Description:	Share ownership while pointing at another object
	// ----------------------------------------------------------------
	template <typename T2>
	FSharedPtr(const FSharedPtr<T2>& Owner, T* pAlias) : m_pPtr(pAlias), m_pRefCount(Owner.m_pRefCount)
	{
		F_ASSERT(Owner.m_pPtr != nullptr && Owner.m_pRefCount != nullptr && pAlias != nullptr);
		m_pRefCount->IncrementHard();
	}

	// ----------------------------------------------------------------
	// Function:	FSharedPtr
	// Description:	Transfer ownership while pointing at another object
	// ----------------------------------------------------------------
	template <typename T2>
	FSharedPtr(FSharedPtr<T2>&& Owner, T* pAlias) noexcept : m_pPtr(pAlias), m_pRefCount(Owner.m_pRefCount)
	{
		F_ASSERT(Owner.m_pPtr != nullptr && Owner.m_pRefCount != nullptr && pAlias != nullptr);

		Owner.m_pPtr = nullptr;
		Owner.m_pRefCount = nullptr;
	}

	// ----------------------------------------------------------------
	// Function:	FSharedPtr
	// Description:	Copy-construct with type checks for FClass objects
	// ----------------------------------------------------------------
	template <typename T2>
	FSharedPtr(const FSharedPtr<T2>& p) : m_pPtr(nullptr), m_pRefCount(nullptr)
	{
		if (p.m_pPtr && p.m_pRefCount)
		{
			m_pPtr = FSafeCast<T>(p.m_pPtr);
			m_pRefCount = FSafeCast<FReferenceCountBase>(p.m_pRefCount);
			m_pRefCount->IncrementHard();
		}
	}

	// ----------------------------------------------------------------
	// Function:	~FSharedPtr
	// Description:	N/A
	// ----------------------------------------------------------------
	~FSharedPtr()
	{
		Reset();
	}

	// ----------------------------------------------------------------
	// Function:	Reset
	// Description:	N/A
	// ----------------------------------------------------------------
	void Reset(T* pPtr = nullptr)
	{
		// Delete object if this is the last reference to it
		if (m_pRefCount && m_pRefCount->DecrementHard() == 0)
		{
			m_pRefCount->Delete();

			// Release the weak reference held by the hard references
			if (m_pRefCount->DecrementWeak() == 0)
				delete m_pRefCount;
		}

		m_pPtr = nullptr;
		m_pRefCount = nullptr;

		if (pPtr != nullptr)
			*this = FSharedPtr<T>(pPtr);
	}

	// ----------------------------------------------------------------
	// Function:	operator =
	// Description:	N/A
	// ----------------------------------------------------------------
	FSharedPtr<T>& operator = (const FSharedPtr<T>& sp)
	{
		if (m_pPtr != sp.m_pPtr || m_pRefCount != sp.m_pRefCount)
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
	// Function:	operator =
	// Description:	N/A
	// ----------------------------------------------------------------
	FSharedPtr<T>& operator = (FSharedPtr<T>&& sp)
	{
		if (m_pPtr != sp.m_pPtr || m_pRefCount != sp.m_pRefCount)
		{
			Reset();

			m_pPtr = sp.m_pPtr;
			m_pRefCount = sp.m_pRefCount;

			sp.m_pPtr = nullptr;
			sp.m_pRefCount = nullptr;
		}

		return *this;
	}

	// ----------------------------------------------------------------
	// Function:	GetHardReferenceCount
	// Description:	N/A
	// ----------------------------------------------------------------
	int GetHardReferenceCount() const
	{
		if (m_pPtr == nullptr || m_pRefCount == nullptr)
			return 0;

		F_ASSERT(m_pRefCount->GetHardCount() > 0);
		return m_pRefCount->GetHardCount();
	}

	F_INLINE T& operator * () const { return *m_pPtr; }
	F_INLINE T* operator -> () const { return m_pPtr; }
	F_INLINE bool operator <  (const FWeakPtr<T>& o) const { return m_pRefCount < o.m_pRefCount; }
	F_INLINE bool operator == (const FWeakPtr<T>& o) const { return m_pRefCount == o.m_pRefCount; }
	F_INLINE bool operator != (const FWeakPtr<T>& o) const { return m_pRefCount != o.m_pRefCount; }
	F_INLINE bool operator <  (const FSharedPtr<T>& o) const { return m_pRefCount < o.m_pRefCount; }
	F_INLINE bool operator == (const FSharedPtr<T>& o) const { return m_pRefCount == o.m_pRefCount; }
	F_INLINE bool operator != (const FSharedPtr<T>& o) const { return m_pRefCount != o.m_pRefCount; }
	F_INLINE bool operator == (decltype(nullptr)) const { return m_pRefCount == nullptr; }
	F_INLINE bool operator != (decltype(nullptr)) const { return m_pRefCount != nullptr; }
	F_INLINE operator T* () const { return m_pPtr; }
	F_INLINE T* GetPtr () const { return m_pPtr; }

	// ----------------------------------------------------------------
	// Function:	New
	// Description:	Create an object with a separate reference count allocation
	// ----------------------------------------------------------------
	template <typename... TArgs>
	static FSharedPtr<T> New(TArgs&&... Args)
	{
		return FSharedPtr<T>(new T(static_cast<TArgs&&>(Args)...));
	}

	// ----------------------------------------------------------------
	// Function:	NewInplace
	// Description:	Create an object stored in the same allocation as the reference count
	// ----------------------------------------------------------------
	template <typename... TArgs>
	static FSharedPtr<T> NewInplace(TArgs&&... Args)
	{
		FReferenceCountInplace<T>* pRefCount = new FReferenceCountInplace<T>(static_cast<TArgs&&>(Args)...);
		return FSharedPtr<T>(pRefCount->GetPtr(), static_cast<FReferenceCountBase*>(pRefCount));
	}

private:
	// ----------------------------------------------------------------
	// Function:	FSharedPtr
	// Description:	N/A
	// ----------------------------------------------------------------
	F_INLINE explicit FSharedPtr(T* p, FReferenceCountBase* pRefCount) : m_pPtr(p), m_pRefCount(pRefCount)
	{
		F_ASSERT(p != nullptr && pRefCount != nullptr && pRefCount->GetHardCount() > 0);
	}

	template <typename T0, typename T1>	friend FSharedPtr<T0> FSafeCast(const FSharedPtr<T1>&);
	template <typename T0, typename T1>	friend FSharedPtr<T0> FDynamicCast(const FSharedPtr<T1>&);

private:
	T* m_pPtr;
	FReferenceCountBase* m_pRefCount;
};

// ----------------------------------------------------------------
// Class:		FWeakPtr
// Description:	Reference counted pointer without ownership
// ----------------------------------------------------------------
template <class T>
class FWeakPtr
{
	friend class FSharedPtr<T>;

public:
	// ----------------------------------------------------------------
	// Function:	FWeakPtr
	// Description:	N/A
	// ----------------------------------------------------------------
	F_INLINE FWeakPtr() : m_pPtr(nullptr), m_pRefCount(nullptr)
	{
	}

	// ----------------------------------------------------------------
	// Function:	FWeakPtr
	// Description:	N/A
	// ----------------------------------------------------------------
	FWeakPtr(FWeakPtr<T>&& wp) : m_pPtr(wp.m_pPtr), m_pRefCount(wp.m_pRefCount)
	{
		wp.m_pPtr = nullptr;
		wp.m_pRefCount = nullptr;
	}

	// ----------------------------------------------------------------
	// Function:	FWeakPtr
	// Description:	N/A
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
	// Description:	N/A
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
	// Description:	N/A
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
	// Description:	N/A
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
	// Description:	N/A
	// ----------------------------------------------------------------
	~FWeakPtr()
	{
		Reset();
	}

	// ----------------------------------------------------------------
	// Function:	Reset
	// Description:	N/A
	// ----------------------------------------------------------------
	void Reset()
	{
		// Delete reference count object if this is the last smart pointer object
		if (m_pRefCount && m_pRefCount->DecrementWeak() == 0)
			delete m_pRefCount;

		m_pPtr = nullptr;
		m_pRefCount = nullptr;
	}

	// ----------------------------------------------------------------
	// Function:	Lock
	// Description:	N/A
	// ----------------------------------------------------------------
	FSharedPtr<T> Lock() const
	{
		if (m_pRefCount && m_pRefCount->IncrementHardNotZero())
			return FSharedPtr<T>(m_pPtr, m_pRefCount);
		else
			return nullptr;
	}

	// ----------------------------------------------------------------
	// Function:	operator =
	// Description:	N/A
	// ----------------------------------------------------------------
	FWeakPtr<T>& operator = (const FWeakPtr<T>& wp)
	{
		if (m_pPtr != wp.m_pPtr || m_pRefCount != wp.m_pRefCount)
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

	F_INLINE bool operator <  (const FWeakPtr<T>& o) const { return m_pRefCount < o.m_pRefCount; }
	F_INLINE bool operator == (const FWeakPtr<T>& o) const { return m_pRefCount == o.m_pRefCount; }
	F_INLINE bool operator != (const FWeakPtr<T>& o) const { return m_pRefCount != o.m_pRefCount; }
	F_INLINE bool operator == (const FSharedPtr<T>& o) const { return m_pRefCount == o.m_pRefCount; }
	F_INLINE bool operator != (const FSharedPtr<T>& o) const { return m_pRefCount != o.m_pRefCount; }

private:
	T* m_pPtr;
	FReferenceCountBase* m_pRefCount;
};

// ----------------------------------------------------------------
// Function:	FSafeCast
// Description:	N/A
// ----------------------------------------------------------------
template <typename T0, typename T1>
FSharedPtr<T0> FSafeCast(const FSharedPtr<T1>& Object)
{
	if (Object)
	{
		Object.m_pRefCount->IncrementHard(); // IncrementHardNotZero not required here since scoping guarantees a valid object
		return FSharedPtr<T0>(FSafeCast<T0>(Object.m_pPtr), Object.m_pRefCount);
	}

	return nullptr;
}

// ----------------------------------------------------------------
// Function:	FDynamicCast
// Description:	N/A
// ----------------------------------------------------------------
template <typename T0, typename T1>
FSharedPtr<T0> FDynamicCast(const FSharedPtr<T1>& Object)
{
	T0* pCastedPtr = FDynamicCast<T0>(Object.m_pPtr);
	if (pCastedPtr)
	{
		Object.m_pRefCount->IncrementHard(); // IncrementHardNotZero not required here since scoping guarantees a valid object
		return FSharedPtr<T0>(pCastedPtr, Object.m_pRefCount);
	}

	return nullptr;
}
