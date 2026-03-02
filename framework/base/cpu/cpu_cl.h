// ----------------------------------------------------------------
// File: cpu_cl.h
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#pragma once

#include <intrin.h>

// ----------------------------------------------------------------
// Namespace:	FCpu
// Description: N/A
// ----------------------------------------------------------------
namespace FCpu
{
	// Byteswap 16-bit value
	F_INLINE uint16 ByteSwap16(uint16 Value) { return _byteswap_ushort(Value); }
	// Byteswap 32-bit value
	F_INLINE uint32 ByteSwap32(uint32 Value) { return _byteswap_ulong(Value); }
	// Byteswap 64-bit value
	F_INLINE uint64 ByteSwap64(uint64 Value) { return _byteswap_uint64(Value); }
	// Bitscan forward 32-bit
	F_INLINE uint32 BitScanForward32(uint32 Mask) { unsigned long i = 0; ::_BitScanForward(&i, Mask); return i; }
	// Bitscan forward 64-bit
	F_INLINE uint32 BitScanForward64(uint64 Mask) { unsigned long i = 0; ::_BitScanForward64(&i, Mask); return i; }
	// Bitscan backward 32-bit
	F_INLINE uint32 BitScanReverse32(uint32 Mask) { unsigned long i = 0; ::_BitScanReverse(&i, Mask); return i; }
	// Bitscan backward 64-bit
	F_INLINE uint32 BitScanReverse64(uint64 Mask) { unsigned long i = 0; ::_BitScanReverse64(&i, Mask); return i; }
	// Count number of set bits 32-bit (population count)
	F_INLINE uint32 PopCount32(uint32 Value) { return uint32(__popcnt(Value)); }
	// Count number of set bits 64-bit (population count)
	F_INLINE uint32 PopCount64(uint64 Value) { return uint32(__popcnt64(Value)); }
	// Prefetch cache line into L1
#if defined(_M_X64) || defined(_M_IX86)
	F_INLINE void Prefetch(const void* pAddr) { _mm_prefetch((const char*)pAddr, _MM_HINT_T0); }
#elif defined(_M_ARM64) || defined(_M_ARM)
	F_INLINE void Prefetch(const void* pAddr) { __prefetch(pAddr); }
#endif
}
