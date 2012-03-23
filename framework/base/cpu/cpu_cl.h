// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// File: cpu_cl.h
//
// Copyright (C) Markus Buretorp
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

#pragma once

// Rely on LTCG to optimize the following functions as intrinsics

int32 FAtomicAdd(int32& rDst, int32 Add);
int32 FAtomicSub(int32& rDst, int32 Sub);
int32 FAtomicIncrement(int32& rDst);
int32 FAtomicDecrement(int32& rDst);
int32 FAtomicExchange(int32& rDst, int32 Val);
int32 FAtomicCompareExchange(int32& rDst, int32 Cmp, int32 Val);

uint32 FAtomicAdd(uint32& rDst, uint32 Add);
uint32 FAtomicSub(uint32& rDst, uint32 Sub);
uint32 FAtomicIncrement(uint32& rDst);
uint32 FAtomicDecrement(uint32& rDst);
uint32 FAtomicExchange(uint32& rDst, uint32 Val);
uint32 FAtomicCompareExchange(uint32& rDst, uint32 Cmp, uint32 Val);

void* FAtomicExchange(void*& rDst, void* Val);
void* FAtomicCompareExchange(void*& rDst, void* Cmp, void* Val);

// Byteswap 16-bit value
uint16 FByteSwap16(uint16 Value);
// Byteswap 32-bit value
uint32 FByteSwap32(uint32 Value);
// Byteswap 64-bit value
uint64 FByteSwap64(uint64 Value);
// Bitscan forward
uint32 FBitScanForward32(uint32 Mask);
// Bitscan backward
uint32 FBitScanReverse32(uint32 Mask);

// Read/write memory barrier
void FReadWriteBarrier();
