// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// File: cpu_gcc.h
//
// Copyright (C) Markus Buretorp
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

#pragma once

F_FORCEINLINE uint16 FByteSwap16(uint16 Value)			{ return (Value >> 8) | ((Value & 0xFF) << 8); }
F_FORCEINLINE uint32 FByteSwap32(uint32 Value)			{ return __builtin_bswap32(Value); }
F_FORCEINLINE uint64 FByteSwap64(uint64 Value)			{ return __builtin_bswap64(Value); }

F_FORCEINLINE uint32 FBitScanForward32(uint32 Mask)		{ return __builtin_ctz(Mask); }
F_FORCEINLINE uint32 FBitScanReverse32(uint32 Mask)		{ return __builtin_clz(Mask); }
