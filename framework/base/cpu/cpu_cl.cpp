// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// File: cpu_cl.cpp
//
// Copyright (C) Markus Buretorp
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

#include <intrin.h>
#include <framework/base/base.h>

// Shouldn't be needed when compiling with /Oi
#pragma intrinsic(_ReadWriteBarrier)
#pragma intrinsic(_byteswap_ushort)
#pragma intrinsic(_byteswap_ulong)
#pragma intrinsic(_byteswap_uint64)
#pragma intrinsic(_BitScanForward)
#pragma intrinsic(_BitScanReverse)

#pragma intrinsic(_InterlockedExchangeAdd)
#pragma intrinsic(_InterlockedIncrement)
#pragma intrinsic(_InterlockedDecrement)
#pragma intrinsic(_InterlockedExchange)
#pragma intrinsic(_InterlockedCompareExchange)

#if defined(_M_IA64) || defined(_M_AMD64)
#	pragma intrinsic(_InterlockedExchangePointer)
#	pragma intrinsic(_InterlockedCompareExchangePointer)
#endif

int32 FAtomicAdd(int32& rDst, int32 Add)							{ return _InterlockedExchangeAdd((volatile long*)&rDst,  Add); }
int32 FAtomicSub(int32& rDst, int32 Sub)							{ return _InterlockedExchangeAdd((volatile long*)&rDst, -(int32)Sub); }
int32 FAtomicIncrement(int32& rDst)									{ return _InterlockedIncrement((volatile long*)&rDst) - 1; }
int32 FAtomicDecrement(int32& rDst)									{ return _InterlockedDecrement((volatile long*)&rDst) + 1; }
int32 FAtomicExchange(int32& rDst, int32 Val)						{ return _InterlockedExchange((volatile long*)&rDst, Val); }
int32 FAtomicCompareExchange(int32& rDst, int32 Cmp, int32 Val)		{ return _InterlockedCompareExchange((volatile long*)&rDst, Val, Cmp); }

uint32 FAtomicAdd(uint32& rDst, uint32 Add)							{ return _InterlockedExchangeAdd((volatile long*)&rDst,  Add); }
uint32 FAtomicSub(uint32& rDst, uint32 Sub)							{ return _InterlockedExchangeAdd((volatile long*)&rDst, -(int32)Sub); }
uint32 FAtomicIncrement(uint32& rDst)								{ return _InterlockedIncrement((volatile long*)&rDst) - 1; }
uint32 FAtomicDecrement(uint32& rDst)								{ return _InterlockedDecrement((volatile long*)&rDst) + 1; }
uint32 FAtomicExchange(uint32& rDst, uint32 Val)					{ return _InterlockedExchange((volatile long*)&rDst, Val); }
uint32 FAtomicCompareExchange(uint32& rDst, uint32 Cmp, uint32 Val)	{ return _InterlockedCompareExchange((volatile long*)&rDst, Val, Cmp); }

#if defined(_M_IA64) || defined(_M_AMD64)
void* FAtomicExchange(void*& rDst, void* Val)						{ return _InterlockedExchangePointer((void* volatile*)&rDst, Val); }
void* FAtomicCompareExchange(void*& rDst, void* Cmp, void* Val)		{ return _InterlockedCompareExchangePointer((void* volatile*)&rDst, Val, Cmp); }
#else
void* FAtomicExchange(void*& rDst, void* Val)						{ return (void*)_InterlockedExchange((volatile long*)&rDst, (long)Val); }
void* FAtomicCompareExchange(void*& rDst, void* Cmp, void* Val)		{ return (void*)_InterlockedCompareExchange((volatile long*)&rDst, (long)Val, (long)Cmp); }
#endif

uint16 FByteSwap16(uint16 Value) 									{ return _byteswap_ushort(Value); }
uint32 FByteSwap32(uint32 Value) 									{ return _byteswap_ulong(Value); }
uint64 FByteSwap64(uint64 Value) 									{ return _byteswap_uint64(Value); }
uint32 FBitScanForward32(uint32 Mask) 								{ unsigned long i; _BitScanForward(&i, Mask); return i; }
uint32 FBitScanReverse32(uint32 Mask) 								{ unsigned long i; _BitScanReverse(&i, Mask); return i; }

void FReadWriteBarrier()											{ _ReadWriteBarrier(); }
