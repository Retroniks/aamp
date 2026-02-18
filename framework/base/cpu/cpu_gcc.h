// ----------------------------------------------------------------
// File: cpu_gcc.h
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#pragma once

// Byteswap 16-bit value
F_INLINE uint16 FByteSwap16(uint16 Value) { return __builtin_bswap16(Value); }
// Byteswap 32-bit value
F_INLINE uint32 FByteSwap32(uint32 Value) { return __builtin_bswap32(Value); }
// Byteswap 64-bit value
F_INLINE uint64 FByteSwap64(uint64 Value) { return __builtin_bswap64(Value); }
// Bitscan forward
F_INLINE uint32 FBitScanForward32(uint32 Mask) { return Mask ? __builtin_ctz(Mask) : 0; }
// Bitscan backward
F_INLINE uint32 FBitScanReverse32(uint32 Mask) { return Mask ? __builtin_clz(Mask)^31 : 0; }
// Count number of set bits (population count)
F_INLINE uint32 FPopCount32(uint32 Value) { return uint32(__builtin_popcount(Value)); }