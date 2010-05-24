// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// File: atomic.h
//
// Copyright (C) Markus Buretorp
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

#ifndef FRAMEWORK_THREAD_ATOMIC_H
#define FRAMEWORK_THREAD_ATOMIC_H

#include <framework/base/base.h>

// ----------------------------------------------------------------
// Types definitions
//
#ifdef F_COMPILER_CL
	typedef F_ALIGN(4) volatile int32	atomic_int32;
	typedef F_ALIGN(4) volatile uint32	atomic_uint32;
	typedef F_ALIGN(4) volatile void*	atomic_voidp;
	#define F_ATOMIC					F_ALIGN(4) volatile
	#define F_ATOMIC_POSTFN				volatile
#else
	typedef F_ALIGN(4) int32 			atomic_int32;
	typedef F_ALIGN(4) uint32 			atomic_uint32;
	typedef F_ALIGN(4) void*			atomic_voidp;
	#define F_ATOMIC					F_ALIGN(4) volatile
	#define F_ATOMIC_POSTFN
#endif

int32 FAtomicAdd(atomic_int32 &rDst, int32 Add);
int32 FAtomicSub(atomic_int32 &rDst, int32 Sub);
int32 FAtomicExchange(atomic_int32 &rDst, int32 Val);
int32 FAtomicIncrement(atomic_int32 &rDst);
int32 FAtomicDecrement(atomic_int32 &rDst);
int32 FAtomicCompareExchange(atomic_int32 &rDst, int32 Cmp, int32 Val);

uint32 FAtomicAdd(atomic_uint32 &rDst, uint32 Add);
uint32 FAtomicSub(atomic_uint32 &rDst, uint32 Sub);
uint32 FAtomicExchange(atomic_uint32 &rDst, uint32 Val);
uint32 FAtomicIncrement(atomic_uint32 &rDst);
uint32 FAtomicDecrement(atomic_uint32 &rDst);
uint32 FAtomicCompareExchange(atomic_uint32 &rDst, uint32 Cmp, uint32 Val);

void* FAtomicExchange(atomic_voidp &rDst, void* Val);
void* FAtomicCompareExchange(atomic_voidp &rDst, void* Cmp, void* Val);

#endif
