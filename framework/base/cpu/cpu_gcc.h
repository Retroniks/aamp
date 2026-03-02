// ----------------------------------------------------------------
// File: cpu_gcc.h
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#pragma once

// ----------------------------------------------------------------
// Namespace:	FCpu
// Description: N/A
// ----------------------------------------------------------------
namespace FCpu
{
	// Byteswap 16-bit value
	F_INLINE uint16 ByteSwap16(uint16 Value) { return __builtin_bswap16(Value); }
	// Byteswap 32-bit value
	F_INLINE uint32 ByteSwap32(uint32 Value) { return __builtin_bswap32(Value); }
	// Byteswap 64-bit value
	F_INLINE uint64 ByteSwap64(uint64 Value) { return __builtin_bswap64(Value); }
	// Bitscan forward 32-bit
	F_INLINE uint32 BitScanForward32(uint32 Mask) { return Mask ? __builtin_ctz(Mask) : 0; }
	// Bitscan forward 64-bit
	F_INLINE uint32 BitScanForward64(uint64 Mask) { return Mask ? uint32(__builtin_ctzll(Mask)) : 0; }
	// Bitscan backward 32-bit
	F_INLINE uint32 BitScanReverse32(uint32 Mask) { return Mask ? __builtin_clz(Mask)^31 : 0; }
	// Bitscan backward 64-bit
	F_INLINE uint32 BitScanReverse64(uint64 Mask) { return Mask ? uint32(__builtin_clzll(Mask) ^ 63) : 0; }
	// Count number of set bits 32-bit (population count)
	F_INLINE uint32 PopCount32(uint32 Value) { return uint32(__builtin_popcount(Value)); }
	// Count number of set bits 64-bit (population count)
	F_INLINE uint32 PopCount64(uint64 Value) { return uint32(__builtin_popcountll(Value)); }
	// Prefetch cache line into L1
	F_INLINE void Prefetch(const void* pAddr) { __builtin_prefetch(pAddr, 0, 3); }
}
