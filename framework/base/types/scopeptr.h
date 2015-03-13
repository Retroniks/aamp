// ----------------------------------------------------------------
// File: scopeptr.h
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#pragma once

#include <framework/base/base.h>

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
