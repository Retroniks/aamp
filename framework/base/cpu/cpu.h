// ----------------------------------------------------------------
// File: cpu.h
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#pragma once

#include <bit>

#if defined F_COMPILER_CL
#	include "cpu_cl.h"
#elif defined F_COMPILER_GCC || defined F_COMPILER_CLANG
#	include "cpu_gcc.h"
#else
#	error "Unsupported compiler"
#endif

// ----------------------------------------------------------------
// Class:		FByteSwapUtil
// Description: Generic byte swap
// ----------------------------------------------------------------
template <typename T, int TSIZE>
class FByteSwapUtil
{
public:
	static void Swap(T& rValue)
	{
		const T Copy = rValue;
		const int8* pSrc = (int8*)&Copy + TSIZE - 1;
		int8* pDst = (int8*)&rValue;

		for (int i = 0; i < TSIZE; i++)
			*pDst++ = *pSrc--;
	}
};

// ----------------------------------------------------------------
// Class:		FByteSwapUtil
// Description: 8-bit
// ----------------------------------------------------------------
template <typename T>
class FByteSwapUtil<T, 1>
{
public:
	static void Swap(T&) { }
};

// ----------------------------------------------------------------
// Class:		FByteSwapUtil
// Description: 16-bit
// ----------------------------------------------------------------
template <typename T>
class FByteSwapUtil<T, 2>
{
public:
	static void Swap(T& rValue)
	{
		rValue = std::bit_cast<T>(FCpu::ByteSwap16(std::bit_cast<uint16>(rValue)));
	}
};

// ----------------------------------------------------------------
// Class:		FByteSwapUtil
// Description: 32-bit
// ----------------------------------------------------------------
template <typename T>
class FByteSwapUtil<T, 4>
{
public:
	static void Swap(T& rValue)
	{
		rValue = std::bit_cast<T>(FCpu::ByteSwap32(std::bit_cast<uint32>(rValue)));
	}
};

// ----------------------------------------------------------------
// Class:		FByteSwapUtil
// Description: 64-bit
// ----------------------------------------------------------------
template <typename T>
class FByteSwapUtil<T, 8>
{
public:
	static void Swap(T& rValue)
	{
		rValue = std::bit_cast<T>(FCpu::ByteSwap64(std::bit_cast<uint64>(rValue)));
	}
};

// ----------------------------------------------------------------
// Namespace:	FCpu
// Description: N/A
// ----------------------------------------------------------------
namespace FCpu
{
	namespace Thread
	{
		enum
		{
			FLAG_FTZ = F_BIT(0) // Flush to zero (denormals are zero)
		};

		// Set default CPU flags for the current thread
		void DefaultInit();
		// Set CPU flags for the current thread
		void SetFlags(uint32 Flags);
		// Get CPU flags for the current thread
		uint32 GetFlags();
	}

#if defined F_CPU_ENDIAN_LITTLE
	template<class T> F_INLINE void ByteSwapLEtoCPU(T&)	{ }
	template<class T> F_INLINE void ByteSwapBEtoCPU(T& v)	{ FByteSwapUtil<T, sizeof(T)>::Swap(v); }
	template<class T> F_INLINE void ByteSwapCPUtoLE(T&)	{ }
	template<class T> F_INLINE void ByteSwapCPUtoBE(T& v)	{ FByteSwapUtil<T, sizeof(T)>::Swap(v); }
#elif defined F_CPU_ENDIAN_BIG
	template<class T> F_INLINE void ByteSwapLEtoCPU(T& v)	{ FByteSwapUtil<T, sizeof(T)>::Swap(v); }
	template<class T> F_INLINE void ByteSwapBEtoCPU(T&)	{ }
	template<class T> F_INLINE void ByteSwapCPUtoLE(T& v)	{ FByteSwapUtil<T, sizeof(T)>::Swap(v); }
	template<class T> F_INLINE void ByteSwapCPUtoBE(T&)	{ }
#else
#	error "CPU endian not defined"
#endif
}
