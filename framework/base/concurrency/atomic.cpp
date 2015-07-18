// ----------------------------------------------------------------
// File: atomic.h
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#include <atomic>
#include "atomic.h"

// The following code uses std::atomic in a way it never was meant to.
// The reason why is that we don't want to include <atomic> in any header file
// as it really slows down compilation times. Asserts are added to catch any
// cases were this hack would fail.

// ----------------------------------------------------------------
// Function:	ConstructAtomicObject
// Description: N/A
// ----------------------------------------------------------------
template <typename T> void ConstructAtomicObject(T& rValue)
{
	F_ASSERT_STATIC(sizeof(T) == sizeof(std::atomic<T>));
	std::atomic<T>* F_UNUSED pAtomic = FPlacementNew<std::atomic<T>>(&rValue);
	F_ASSERT(pAtomic != nullptr && pAtomic->is_lock_free());
}

#define STD_ATOMIC_GET()							reinterpret_cast<std::atomic<LAtomicType>*>(&m_Value)
#define STD_ATOMIC_GET_CONST()						reinterpret_cast<const std::atomic<LAtomicType>*>(&m_Value)
#define STD_ATOMIC_CONSTRUCT()						ConstructAtomicObject(m_Value)
#define STD_ATOMIC_DESTRUCT()						STD_ATOMIC_GET()->~atomic();
#define STD_ATOMIC_EXCHANGE(v)						STD_ATOMIC_GET()->exchange(v)
#define STD_ATOMIC_COMPARE_EXCHANGE_WEAK(e, d)		STD_ATOMIC_GET()->compare_exchange_weak(e, d)
#define STD_ATOMIC_COMPARE_EXCHANGE_STRONG(e, d)	STD_ATOMIC_GET()->compare_exchange_strong(e, d)
#define STD_ATOMIC_ADD(v)							STD_ATOMIC_GET()->fetch_add(v)
#define STD_ATOMIC_SUB(v)							STD_ATOMIC_GET()->fetch_sub(v)

#ifdef F_COMPILER_CL
// The code generation for std::atomic::load is absolutely horrendous in VS2012. This is a temp workaround for x86
#	define STD_ATOMIC_LOAD()						*(volatile LAtomicType*)&m_Value
#else
#	define STD_ATOMIC_LOAD()						STD_ATOMIC_GET_CONST()->load()
#endif

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
/*
// ----------------------------------------------------------------
// Function:	FAtomic16
// Description: N/A
// ----------------------------------------------------------------
FAtomic16::FAtomic16()
{
	STD_ATOMIC_CONSTRUCT();
}

// ----------------------------------------------------------------
// Function:	~FAtomic16
// Description: N/A
// ----------------------------------------------------------------
FAtomic16::~FAtomic16()
{
	STD_ATOMIC_DESTRUCT();
}

// ----------------------------------------------------------------
// Function:	LoadAdd
// Description: N/A
// ----------------------------------------------------------------
int16 FAtomic16::LoadAdd(int16 v)
{
	return STD_ATOMIC_ADD(v);
}

// ----------------------------------------------------------------
// Function:	LoadSubtract
// Description: N/A
// ----------------------------------------------------------------
int16 FAtomic16::LoadSubtract(int16 v)
{
	return STD_ATOMIC_SUB(v);
}

// ----------------------------------------------------------------
// Function:	Load
// Description: N/A
// ----------------------------------------------------------------
int16 FAtomic16::Load() const
{
	return STD_ATOMIC_LOAD();
}

// ----------------------------------------------------------------
// Function:	Exchange
// Description: N/A
// ----------------------------------------------------------------
int16 FAtomic16::Exchange(int16 v)
{
	return STD_ATOMIC_EXCHANGE(v);
}

// ----------------------------------------------------------------
// Function:	CompareExchangeWeak
// Description: N/A
// ----------------------------------------------------------------
bool FAtomic16::CompareExchangeWeak(int16 Expected, int16 Desired)
{
	return STD_ATOMIC_COMPARE_EXCHANGE_WEAK(Expected, Desired);
}

// ----------------------------------------------------------------
// Function:	CompareExchangeStrong
// Description: N/A
// ----------------------------------------------------------------
bool FAtomic16::CompareExchangeStrong(int16 Expected, int16 Desired)
{
	return STD_ATOMIC_COMPARE_EXCHANGE_STRONG(Expected, Desired);
}
*/
////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

// ----------------------------------------------------------------
// Function:	FAtomic32
// Description: N/A
// ----------------------------------------------------------------
FAtomic32::FAtomic32()
{
	STD_ATOMIC_CONSTRUCT();
}

// ----------------------------------------------------------------
// Function:	~FAtomic32
// Description: N/A
// ----------------------------------------------------------------
FAtomic32::~FAtomic32()
{
	STD_ATOMIC_DESTRUCT();
}

// ----------------------------------------------------------------
// Function:	LoadAdd
// Description: N/A
// ----------------------------------------------------------------
int32 FAtomic32::LoadAdd(int32 v)
{
	return STD_ATOMIC_ADD(v);
}

// ----------------------------------------------------------------
// Function:	LoadSubtract
// Description: N/A
// ----------------------------------------------------------------
int32 FAtomic32::LoadSubtract(int32 v)
{
	return STD_ATOMIC_SUB(v);
}

// ----------------------------------------------------------------
// Function:	Load
// Description: N/A
// ----------------------------------------------------------------
int32 FAtomic32::Load() const
{
	return STD_ATOMIC_LOAD();
}

// ----------------------------------------------------------------
// Function:	Exchange
// Description: N/A
// ----------------------------------------------------------------
int32 FAtomic32::Exchange(int32 v)
{
	return STD_ATOMIC_EXCHANGE(v);
}

// ----------------------------------------------------------------
// Function:	CompareExchangeWeak
// Description: N/A
// ----------------------------------------------------------------
bool FAtomic32::CompareExchangeWeak(int32 Expected, int32 Desired)
{
	return STD_ATOMIC_COMPARE_EXCHANGE_WEAK(Expected, Desired);
}

// ----------------------------------------------------------------
// Function:	CompareExchangeStrong
// Description: N/A
// ----------------------------------------------------------------
bool FAtomic32::CompareExchangeStrong(int32 Expected, int32 Desired)
{
	return STD_ATOMIC_COMPARE_EXCHANGE_STRONG(Expected, Desired);
}

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

// ----------------------------------------------------------------
// Function:	FAtomicVoidPointer
// Description: N/A
// ----------------------------------------------------------------
FAtomicVoidPointer::FAtomicVoidPointer()
{
	STD_ATOMIC_CONSTRUCT();
}

// ----------------------------------------------------------------
// Function:	~FAtomicVoidPointer
// Description: N/A
// ----------------------------------------------------------------
FAtomicVoidPointer::~FAtomicVoidPointer()
{
	STD_ATOMIC_DESTRUCT();
}

// ----------------------------------------------------------------
// Function:	Load
// Description: N/A
// ----------------------------------------------------------------
void* FAtomicVoidPointer::Load() const
{
	return STD_ATOMIC_LOAD();
}

// ----------------------------------------------------------------
// Function:	Exchange
// Description: N/A
// ----------------------------------------------------------------
void* FAtomicVoidPointer::Exchange(void* v)
{
	return STD_ATOMIC_EXCHANGE(v);
}

// ----------------------------------------------------------------
// Function:	CompareExchangeWeak
// Description: N/A
// ----------------------------------------------------------------
bool FAtomicVoidPointer::CompareExchangeWeak(void* pExpected, void* pDesired)
{
	return STD_ATOMIC_COMPARE_EXCHANGE_WEAK(pExpected, pDesired);
}

// ----------------------------------------------------------------
// Function:	CompareExchangeStrong
// Description: N/A
// ----------------------------------------------------------------
bool FAtomicVoidPointer::CompareExchangeStrong(void* pExpected, void* pDesired)
{
	return STD_ATOMIC_COMPARE_EXCHANGE_STRONG(pExpected, pDesired);
}
