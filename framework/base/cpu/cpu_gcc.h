// ----------------------------------------------------------------
// File: cpu_gcc.h
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#pragma once

int32 FAtomicAdd(int32& rDst, uint32 Add)							{ return __sync_fetch_and_add(&rDst, Add); }
int32 FAtomicSub(int32& rDst, uint32 Sub)							{ return __sync_fetch_and_sub(&rDst, Sub); }
int32 FAtomicIncrement(int32& rDst)									{ return __sync_fetch_and_add(&rDst, 1); }
int32 FAtomicDecrement(int32& rDst)									{ return __sync_fetch_and_sub(&rDst, 1); }
int32 FAtomicExchange(int32& rDst, uint32 Val)						{ return __sync_lock_test_and_set(&rDst, 0); }
int32 FAtomicCompareExchange(int32& rDst, uint32 Cmp, uint32 Val)	{ return __sync_val_compare_and_swap(&rDst, Cmp, Val); }

uint32 FAtomicAdd(uint32& rDst, uint32 Add)							{ return __sync_fetch_and_add(&rDst, Add); }
uint32 FAtomicSub(uint32& rDst, uint32 Sub)							{ return __sync_fetch_and_sub(&rDst, Sub); }
uint32 FAtomicIncrement(uint32& rDst)								{ return __sync_fetch_and_add(&rDst, 1); }
uint32 FAtomicDecrement(uint32& rDst)								{ return __sync_fetch_and_sub(&rDst, 1); }
uint32 FAtomicExchange(uint32& rDst, uint32 Val)					{ return __sync_lock_test_and_set(&rDst, 0); }
uint32 FAtomicCompareExchange(uint32& rDst, uint32 Cmp, uint32 Val)	{ return __sync_val_compare_and_swap(&rDst, Cmp, Val); }

void* FAtomicExchange(void*& rDst, void* Val)						{ return __sync_lock_test_and_set(&rDst, 0); }
void* FAtomicCompareExchange(void*& rDst, void* Cmp, void* Val)		{ return __sync_val_compare_and_swap(&rDst, Cmp, Val); }

// Byteswap 16-bit value
F_FORCEINLINE uint16 FByteSwap16(uint16 Value)						{ return (Value >> 8) | ((Value & 0xFF) << 8); }
// Byteswap 32-bit value
F_FORCEINLINE uint32 FByteSwap32(uint32 Value)						{ return __builtin_bswap32(Value); }
// Byteswap 64-bit value
F_FORCEINLINE uint64 FByteSwap64(uint64 Value)						{ return __builtin_bswap64(Value); }
// Bitscan forward
F_FORCEINLINE uint32 FBitScanForward32(uint32 Mask)					{ return __builtin_ctz(Mask); }
// Bitscan backward
F_FORCEINLINE uint32 FBitScanReverse32(uint32 Mask)					{ return __builtin_clz(Mask); }

// Read/write memory barrier
#define FReadWriteBarrier											__asm__ __volatile__ ("" : : : "memory")
