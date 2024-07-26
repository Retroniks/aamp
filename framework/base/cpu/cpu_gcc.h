// ----------------------------------------------------------------
// File: cpu_gcc.h
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#pragma once

// Byteswap 16-bit value
F_INLINE uint16 FByteSwap16(uint16 Value) { return (Value >> 8) | ((Value & 0xFF) << 8); }
// Byteswap 32-bit value
F_INLINE uint32 FByteSwap32(uint32 Value) { return __builtin_bswap32(Value); }
// Byteswap 64-bit value
F_INLINE uint64 FByteSwap64(uint64 Value) { return __builtin_bswap64(Value); }
// Bitscan forward
F_INLINE uint32 FBitScanForward32(uint32 Mask) { return Mask ? __builtin_ctz(Mask) : 0; }
// Bitscan backward
F_INLINE uint32 FBitScanReverse32(uint32 Mask) { return Mask ? __builtin_clz(Mask)^31 : 0; }