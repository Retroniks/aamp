// ----------------------------------------------------------------
// File: refcount.h
//
// Copyright (C) Marcus Buretorp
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
	virtual ~FReferenceCountBase() { }

	// Increments weak reference count and returns the new value
	F_INLINE uint32 IncrementWeak() { return ++m_Weak; }
	// Increments hard reference count and returns the new value
	F_INLINE uint32 IncrementHard() { return ++m_Hard; }
	// Increments hard reference count if not zero and returns true if successful
	F_INLINE bool IncrementHardNotZero();
	// Decrements weak reference count and returns the new value
	F_INLINE uint32 DecrementWeak() { F_ASSERT(m_Weak > 0); return --m_Weak; }
	// Decrements hard reference count and returns the new value
	F_INLINE uint32 DecrementHard() { F_ASSERT(m_Hard > 0); return --m_Hard; }
	// Returns the number of weak references
	F_INLINE uint32 GetWeakCount() { return m_Weak; }
	// Returns the number of hard references
	F_INLINE uint32 GetHardCount() { return m_Hard; }

	// Delete implementation
	virtual void Delete(const void* pPtr) pure;

private:
	// Hard reference count
	std::atomic<uint32> m_Hard = 1;
	// Weak reference count
	std::atomic<uint32> m_Weak = 0;
};

// ----------------------------------------------------------------
// Function:	IncrementHardNotZero
// Description: N/A
// ----------------------------------------------------------------
bool FReferenceCountBase::IncrementHardNotZero()
{
	while (true)
	{
		uint32 Count = m_Hard.load();
		if (Count == 0)
			return false;

		if (m_Hard.compare_exchange_weak(Count, Count + 1))
			return true;
	}
}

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
