// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// File: cpu_cl.h
//
// Copyright (C) Markus Buretorp
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

#pragma once

#include <intrin.h>

// Shouldn't be needed when compiling with /Oi, I belive...
#pragma intrinsic(_ReadWriteBarrier)
#pragma intrinsic(_byteswap_ushort)
#pragma intrinsic(_byteswap_ulong)
#pragma intrinsic(_byteswap_uint64)
#pragma intrinsic(_BitScanForward)
#pragma intrinsic(_BitScanReverse)

// Byteswap 16-bit value
F_FORCEINLINE uint16 FByteSwap16(uint16 Value)			{ return _byteswap_ushort(Value); }
// Byteswap 32-bit value
F_FORCEINLINE uint32 FByteSwap32(uint32 Value)			{ return _byteswap_ulong(Value); }
// Byteswap 64-bit value
F_FORCEINLINE uint64 FByteSwap64(uint64 Value)			{ return _byteswap_uint64(Value); }
// Bitscan forward
F_FORCEINLINE uint32 FBitScanForward32(uint32 Mask)		{ unsigned long i; _BitScanForward(&i, Mask); return i; }
// Bitscan backward
F_FORCEINLINE uint32 FBitScanReverse32(uint32 Mask)		{ unsigned long i; _BitScanReverse(&i, Mask); return i; }

// Read/write compiler barrier
#define FReadWriteBarrier _ReadWriteBarrier
