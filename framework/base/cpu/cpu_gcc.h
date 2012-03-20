// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// File: cpu_gcc.h
//
// Copyright (C) Markus Buretorp
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

#pragma once

// Byteswap 16-bit value
F_FORCEINLINE uint16 FByteSwap16(uint16 Value)			{ return (Value >> 8) | ((Value & 0xFF) << 8); }
// Byteswap 32-bit value
F_FORCEINLINE uint32 FByteSwap32(uint32 Value)			{ return __builtin_bswap32(Value); }
// Byteswap 64-bit value
F_FORCEINLINE uint64 FByteSwap64(uint64 Value)			{ return __builtin_bswap64(Value); }
// Bitscan forward
F_FORCEINLINE uint32 FBitScanForward32(uint32 Mask)		{ return __builtin_ctz(Mask); }
// Bitscan backward
F_FORCEINLINE uint32 FBitScanReverse32(uint32 Mask)		{ return __builtin_clz(Mask); }

// Read/write compiler barrier
#define FReadWriteBarrier __asm__ __volatile__ ("" : : : "memory")
