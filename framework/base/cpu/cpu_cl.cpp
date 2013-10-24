// ----------------------------------------------------------------
// File: cpu_cl.cpp
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#if defined F_COMPILER_CL

#include <intrin.h>
#include <framework/base/base.h>

// Shouldn't be needed when compiling with /Oi
#pragma intrinsic(_byteswap_ushort)
#pragma intrinsic(_byteswap_ulong)
#pragma intrinsic(_byteswap_uint64)
#pragma intrinsic(_BitScanForward)
#pragma intrinsic(_BitScanReverse)

uint16 FByteSwap16(uint16 Value) 									{ return _byteswap_ushort(Value); }
uint32 FByteSwap32(uint32 Value) 									{ return _byteswap_ulong(Value); }
uint64 FByteSwap64(uint64 Value) 									{ return _byteswap_uint64(Value); }
uint32 FBitScanForward32(uint32 Mask) 								{ unsigned long i; _BitScanForward(&i, Mask); return i; }
uint32 FBitScanReverse32(uint32 Mask) 								{ unsigned long i; _BitScanReverse(&i, Mask); return i; }

#endif
