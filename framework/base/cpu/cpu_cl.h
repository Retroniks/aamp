// ----------------------------------------------------------------
// File: cpu_cl.h
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#pragma once

// Rely on LTCG to optimize the following functions as intrinsics

// Byteswap 16-bit value
uint16 FByteSwap16(uint16 Value);
// Byteswap 32-bit value
uint32 FByteSwap32(uint32 Value);
// Byteswap 64-bit value
uint64 FByteSwap64(uint64 Value);
// Bitscan forward
uint32 FBitScanForward32(uint32 Mask);
// Bitscan backward
uint32 FBitScanReverse32(uint32 Mask);
// Count number of set bits (population count)
uint32 FPopCount32(uint32 Value);
