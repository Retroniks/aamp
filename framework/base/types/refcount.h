// ----------------------------------------------------------------
// File: refcount.h
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#pragma once

#include <framework/base/base.h>
#include <framework/base/concurrency/atomic.h>

// ----------------------------------------------------------------
// Class:		FReferenceCountBase
// Description: N/A
// ----------------------------------------------------------------
class FReferenceCountBase
{
public:
	FReferenceCountBase() : m_Hard(0), m_Weak(0) { }
	virtual ~FReferenceCountBase() { }

	// Increments weak reference count and returns the new value
	F_FORCEINLINE int32 IncrementWeak() { return ++m_Weak; }
	// Increments hard reference count and returns the new value
	F_FORCEINLINE int32 IncrementHard() { return ++m_Hard; }
	// Decrements weak reference count and returns the new value
	F_FORCEINLINE int32 DecrementWeak() { F_ASSERT(m_Weak > 0); return --m_Weak; }
	// Decrements hard reference count and returns the new value
	F_FORCEINLINE int32 DecrementHard() { F_ASSERT(m_Hard > 0); return --m_Hard; }
	// Returns the number of weak references
	F_FORCEINLINE int32 GetWeakCount() { return m_Weak; }
	// Returns the number of hard references
	F_FORCEINLINE int32 GetHardCount() { return m_Hard; }

	// Delete implementation
	virtual void Delete(const void* pPtr) pure;

private:
	// Hard reference count
	FAtomic32 m_Hard;
	// Weak reference count
	FAtomic32 m_Weak;
};

// ----------------------------------------------------------------
// Class:		FReferenceCount
// Description: N/A
// ----------------------------------------------------------------
template <typename T, typename TDeleter = FDefaultDeleter<T>>
class FReferenceCount : public FReferenceCountBase
{
public:
	// Default delete implementation
	virtual void Delete(const void* pPtr) { TDeleter::Delete((T*)pPtr); }
};
