// ----------------------------------------------------------------
// File: cpu_cl.cpp
//
// Copyright (C) Marcus Buretorp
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

#if defined(_M_X64) || defined(_M_ARM64)
#	pragma intrinsic(__popcnt)
#elif defined(_M_IX86)
#	pragma intrinsic(__popcnt16)
#endif

uint16 FByteSwap16(uint16 Value) { return _byteswap_ushort(Value); }
uint32 FByteSwap32(uint32 Value) { return _byteswap_ulong(Value); }
uint64 FByteSwap64(uint64 Value) { return _byteswap_uint64(Value); }
uint32 FBitScanForward32(uint32 Mask) { unsigned long i = 0; _BitScanForward(&i, Mask); return i; }
uint32 FBitScanReverse32(uint32 Mask) { unsigned long i = 0; _BitScanReverse(&i, Mask); return i; }

uint32 FPopCount32(uint32 Value)
{
#if defined(_M_X64) || defined(_M_ARM64)
	return uint32(__popcnt(Value));
#elif defined(_M_IX86)
	return uint32(__popcnt16(uint16(Value)) + __popcnt16(uint16(Value >> 16)));
#else
#	error "Unsupported architecture for FPopCount32"
#endif
}

#endif
