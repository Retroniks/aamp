// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// File: cpu_cl.h
//
// Copyright (C) Markus Buretorp
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

#pragma once
 
#include <intrin.h>

// Make use of BSWAP instruction
extern "C" _Check_return_impl_ unsigned short __cdecl _byteswap_ushort(_In_ unsigned short _Short);
extern "C" _Check_return_impl_ unsigned long  __cdecl _byteswap_ulong (_In_ unsigned long _Long);
extern "C" _Check_return_impl_ unsigned __int64 __cdecl _byteswap_uint64(_In_ unsigned __int64 _Int64);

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
//void _ReadWriteBarrier(void);
//#pragma intrinsic(_ReadWriteBarrier)
#define FReadWriteBarrier _ReadWriteBarrier
