// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// File: atomic.h
//
// Copyright (C) Markus Buretorp
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

#pragma once

#include <framework/base/base.h>

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Class:		FAtomic
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
template <typename T>
class F_ALIGN(4) FAtomic
{
public:
#ifdef F_PLATFORM_WINDOWS
	operator volatile T& () { return m_Value; } 
	volatile T m_Value;
#else
	operator T& () { return m_Value; } 
	T m_Value;
#endif
};

// int32
int32 FAtomicAdd(atomic_int32& rDst, int32 Add);
int32 FAtomicSub(atomic_int32& rDst, int32 Sub);
int32 FAtomicExchange(atomic_int32& rDst, int32 Val);
int32 FAtomicIncrement(atomic_int32& rDst);
int32 FAtomicDecrement(atomic_int32& rDst);
int32 FAtomicCompareExchange(atomic_int32& rDst, int32 Cmp, int32 Val);

// uint32
uint32 FAtomicAdd(atomic_uint32& rDst, uint32 Add);
uint32 FAtomicSub(atomic_uint32& rDst, uint32 Sub);
uint32 FAtomicExchange(atomic_uint32& rDst, uint32 Val);
uint32 FAtomicIncrement(atomic_uint32& rDst);
uint32 FAtomicDecrement(atomic_uint32& rDst);
uint32 FAtomicCompareExchange(atomic_uint32& rDst, uint32 Cmp, uint32 Val);

// void*
void* FAtomicExchange(atomic_voidp& rDst, void* Val);
void* FAtomicCompareExchange(atomic_voidp& rDst, void* Cmp, void* Val);
