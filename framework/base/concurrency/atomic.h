// ----------------------------------------------------------------
// File: atomic.h
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#pragma once

#include <atomic>
using std::atomic;

#include <framework/base/base.h>

// ----------------------------------------------------------------
// Class:		FAtomic32
// Description: Sequentially consistent 32-bit atomic integer
// ----------------------------------------------------------------
class F_ALIGN(4) FAtomic32
{
	typedef int32 LAtomicType;

public:
	// Construct as zero
	FAtomic32();
	// Construct from a non-atomic value
	FAtomic32(LAtomicType v) { Exchange(v); }
	// Destruct
	~FAtomic32();

	// Obtains the value of the atomic object
	LAtomicType Load() const;
	// Adds the argument to the value stored in the atomic object and obtains the value held previously
	LAtomicType Add(LAtomicType v);
	// Subtracts the argument from the value stored in the atomic object and obtains the value held previously
	LAtomicType Subtract(LAtomicType v);
	// Bitwise AND and obtains the value held previously
	LAtomicType BitwiseAnd(LAtomicType v);
	// Bitwise OR and obtains the value held previously
	LAtomicType BitwiseOr(LAtomicType v);
	// Bitwise XOR and obtains the value held previously
	LAtomicType BitwiseXor(LAtomicType v);
	// Replace the value of the atomic object and obtains the value held previously
	LAtomicType Exchange(LAtomicType v);
	// Compares the value with a non-atomic argument and performs atomic exchange if equal or atomic load if not and returns true if changed. Allowed to fail spuriously so use in loops only!
	bool CompareExchangeWeak(LAtomicType Expected, LAtomicType Desired);
	// Compares the value with a non-atomic argument and performs atomic exchange if equal or atomic load if not and returns true if changed
	bool CompareExchangeStrong(LAtomicType Expected, LAtomicType Desired);

	// Load operator
	operator LAtomicType () const { return Load(); }
	// Assignment operator
	void operator = (LAtomicType v) { Exchange(v); }
	// Assignment operator
	void operator = (const FAtomic32& v) { Exchange(v); }
	// Add operator
	void operator += (LAtomicType v) { Add(v); }
	// Subtract operator
	void operator -= (LAtomicType v) { Subtract(v); }
	// Bitwise AND operator
	void operator &= (LAtomicType v) { BitwiseAnd(v); }
	// Bitwise OR operator
	void operator |= (LAtomicType v) { BitwiseOr(v); }
	// Bitwise XOR operator
	void operator ^= (LAtomicType v) { BitwiseXor(v); }
	// Pre-increment operator
	LAtomicType operator ++ () { return Add(1) + 1; }
	// Pre-decrement operator
	LAtomicType operator -- () { return Subtract(1) - 1; }
	// Post-increment operator
	LAtomicType operator ++ (int) { return Add(1); }
	// Post-decrement operator
	LAtomicType operator -- (int) { return Subtract(1); }

private:
	LAtomicType m_Value;
};

// ----------------------------------------------------------------
// Class:		FAtomicVoidPointer
// Description: Sequentially consistent atomic pointer
// ----------------------------------------------------------------
class F_ALIGN(8) FAtomicVoidPointer
{
	typedef void* LAtomicType;

public:
	// Construct nullptr
	FAtomicVoidPointer();
	// Construct from a non-atomic value
	FAtomicVoidPointer(LAtomicType v) { Exchange(v); }
	// Destruct
	~FAtomicVoidPointer();

	// Obtains the value of the atomic object
	LAtomicType Load() const;
	// Replace the value of the atomic object and obtains the value held previously
	LAtomicType Exchange(LAtomicType v);
	// Compares the value with a non-atomic argument and performs atomic exchange if equal or atomic load if not and returns true if changed. Allowed to fail spuriously so use in loops only!
	bool CompareExchangeWeak(LAtomicType pExpected, LAtomicType pDesired);
	// Compares the value with a non-atomic argument and performs atomic exchange if equal or atomic load if not and returns true if changed.
	bool CompareExchangeStrong(LAtomicType pExpected, LAtomicType pDesired);

	// Load operator
	operator LAtomicType () const { return Load(); }
	// Assignment operator
	void operator = (LAtomicType v) { Exchange(v); }
	// Assignment operator
	void operator = (const FAtomicVoidPointer& v) { Exchange(v); }

private:
	LAtomicType m_Value;
};

// ----------------------------------------------------------------
// Class:		FAtomicPointer
// Description: Sequentially consistent atomic pointer
// ----------------------------------------------------------------
template <typename T>
class F_ALIGN(8) FAtomicPointer
{
public:
	// Construct nullptr
	FAtomicPointer() : m_Value(nullptr) { }
	// Construct from a non-atomic value
	FAtomicPointer(T* v) { m_Value.Exchange(v); }

	// Obtains the value of the atomic object
	T* Load() const { return (T*)m_Value.Load(); }
	// Replace the value of the atomic object and obtains the value held previously
	T* Exchange(T* v) { return (T*)m_Value.Exchange(v); }
	// Compares the value with a non-atomic argument and performs atomic exchange if equal or atomic load if not and returns true if changed. Allowed to fail spuriously so use in loops only!
	bool CompareExchangeWeak(T* pExpected, T*pDesired) { return m_Value.CompareExchangeWeak(pExpected, pDesired); }
	// Compares the value with a non-atomic argument and performs atomic exchange if equal or atomic load if not and returns true if changed.
	bool CompareExchangeStrong(T* pExpected, T* pDesired) { return m_Value.CompareExchangeStrong(pExpected, pDesired); }

	// Load operator
	operator T* () const { return Load(); }
	// Assignment operator
	void operator = (T* v) { Exchange(v); }
	// Assignment operator
	void operator = (const FAtomicPointer<T>& v) { Exchange(v); }

private:
	FAtomicVoidPointer m_Value;
};

// ----------------------------------------------------------------
// Class:		FAtomicBool
// Description: Sequentially consistent atomic boolean
// ----------------------------------------------------------------
class F_ALIGN(4) FAtomicBool
{
public:
	// Construct as false
	FAtomicBool() { m_Value = 0; }
	// Construct from a non-atomic value
	FAtomicBool(bool bValue) { m_Value = bValue; }
	// Destruct
	~FAtomicBool() { }

	// Obtains the value of the atomic object
	bool Load() const { return m_Value.Load() != 0; }
	// Replace the value of the atomic object and obtains the value held previously
	bool Exchange(bool v) { return m_Value.Exchange(v) != 0; }
	// Compares the value with a non-atomic argument and performs atomic exchange if equal or atomic load if not and returns true if changed. Allowed to fail spuriously so use in loops only!
	bool CompareExchangeWeak(bool bExpected, bool bDesired) { return m_Value.CompareExchangeWeak(bExpected, bDesired); }
	// Compares the value with a non-atomic argument and performs atomic exchange if equal or atomic load if not and returns true if changed.
	bool CompareExchangeStrong(bool bExpected, bool bDesired) { return m_Value.CompareExchangeStrong(bExpected, bDesired); }

	// Assignment operator
	void operator = (bool v) { m_Value.Exchange(v); }
	// Bitwise AND operator
	void operator &= (bool v) { m_Value.BitwiseAnd(v); }
	// Bitwise OR operator
	void operator |= (bool v) { m_Value.BitwiseOr(v); }
	// Bitwise XOR operator
	void operator ^= (bool v) { m_Value.BitwiseXor(v); }
	// Returns true if set otherwise false
	operator bool () const { return m_Value != 0; }

private:
	FAtomic32 m_Value;
};