// ----------------------------------------------------------------
// File: atomic.h
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#pragma once

#include <framework/base/base.h>

/*
// ----------------------------------------------------------------
// Class:		FAtomic16
// Description: Sequentially consistent 16-bit atomic integer
// ----------------------------------------------------------------
class F_ALIGN(2) FAtomic16
{
	typedef int16 LAtomicType;

public:
	// Construct as zero
	FAtomic16();
	// Construct from a non-atomic value
	FAtomic16(LAtomicType v) { Exchange(v); }
	// Destruct
	~FAtomic16();

	// Obtains the value of the atomic object 
	LAtomicType Load() const;
	// Adds the argument to the value stored in the atomic object and obtains the value held previously 
	LAtomicType LoadAdd(LAtomicType v);
	// Subtracts the argument from the value stored in the atomic object and obtains the value held previously 
	LAtomicType LoadSubtract(LAtomicType v);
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
	void operator = (const FAtomic16& v) { Exchange(v); }
	// LoadAdd to this operator
	void operator += (LAtomicType v) { LoadAdd(v); }
	// Subtract from this operator
	void operator -= (LAtomicType v) { LoadSubtract(v); }
	// Pre-increment operator
	LAtomicType operator ++ () { return LoadAdd(1) + 1; }
	// Pre-decrement operator
	LAtomicType operator -- () { return LoadSubtract(1) - 1; }
	// Post-increment operator
	LAtomicType operator ++ (int) { return LoadAdd(1); }
	// Post-decrement operator
	LAtomicType operator -- (int) { return LoadSubtract(1); }

private:
	LAtomicType m_Value;
};
*/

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
	LAtomicType LoadAdd(LAtomicType v);
	// Subtracts the argument from the value stored in the atomic object and obtains the value held previously 
	LAtomicType LoadSubtract(LAtomicType v);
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
	// LoadAdd to this operator
	void operator += (LAtomicType v) { LoadAdd(v); }
	// Subtract from this operator
	void operator -= (LAtomicType v) { LoadSubtract(v); }
	// Pre-increment operator
	LAtomicType operator ++ () { return LoadAdd(1) + 1; }
	// Pre-decrement operator
	LAtomicType operator -- () { return LoadSubtract(1) - 1; }
	// Post-increment operator
	LAtomicType operator ++ (int) { return LoadAdd(1); }
	// Post-decrement operator
	LAtomicType operator -- (int) { return LoadSubtract(1); }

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
// Class:		FAtomicFlag
// Description: Sequentially consistent atomic flag
// ----------------------------------------------------------------
class F_ALIGN(4) FAtomicFlag
{
public:
	// Construct as false
	FAtomicFlag() { m_Value = 0; }
	// Construct from a non-atomic value
	FAtomicFlag(bool bValue) { m_Value = bValue; }
	// Destruct
	~FAtomicFlag() { }

	// Obtains the value of the atomic object 
	bool Load() const { return m_Value.Load() != 0; }
	// Replace the value of the atomic object and obtains the value held previously
	bool Exchange(bool v) { return m_Value.Exchange(v) != 0; }
	// Compares the value with a non-atomic argument and performs atomic exchange if equal or atomic load if not and returns true if changed. Allowed to fail spuriously so use in loops only!
	bool CompareExchangeWeak(bool bExpected, bool bDesired) { return m_Value.CompareExchangeWeak(bExpected, bDesired); }
	// Compares the value with a non-atomic argument and performs atomic exchange if equal or atomic load if not and returns true if changed.
	bool CompareExchangeStrong(bool bExpected, bool bDesired) { return m_Value.CompareExchangeStrong(bExpected, bDesired); }

	// Assignment operator
	void operator = (bool v) { Exchange(v); }
	// Returns true if set otherwise false
	operator bool () const { return m_Value != 0; }

private:
	FAtomic32 m_Value;
};