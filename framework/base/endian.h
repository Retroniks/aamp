// ----------------------------------------------------------------
// File: endian.h
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#ifndef FRAMEWORK_ENDIAN
#define FRAMEWORK_ENDIAN

#include "base.h"

namespace NFramework
{
	// Generic byte swapper
	template <typename T, int S>
	class TByteSwapper
	{
	public:
		static void Swap(T &v)
		{
			T Res;
			int8 *pSrc = (int8*)&v + S - 1;
			int8 *pDst = (int8*)&Res;

			for (int i = 0; i < S; i++)
				*pDst++ = *pSrc--;

			v = Res;
		}
	};

	// 8-bit
	template <typename T>
	class TByteSwapper<T, 1>
	{
	public:
		static void Swap(T &v) { }
	};

	// 16-bit integer
	template <typename T>
	class TByteSwapper<T, 2>
	{
	public:
		static void Swap(T &v) { v = (v>>8)|((v&0xFF)<<8); }
	};

	// 32-bit integer
	template <typename T>
	class TByteSwapper<T, 4>
	{
	public:
		static void Swap(T &v) { v = ((v>>24)|((v&0xFF0000)>>8)|((v&0xFF00)<<8)|((v&0xFF)<<24)); }
	};

#if defined(CPU_LITTLE_ENDIAN)

	template<class T> void ByteSwapBEtoCPU(T &v) { TByteSwapper<T, sizeof(T)>::Swap(v); }
	template<class T> void ByteSwapLEtoCPU(T &v) { }
	template<class T> void ByteSwapCPUtoLE(T &v) { }
	template<class T> void ByteSwapCPUtoBE(T &v) { TByteSwapper<T, sizeof(T)>::Swap(v); }

#elif defined(CPU_BIG_ENDIAN)

	template<class T> void ByteSwapLEtoCPU(T &v) { TByteSwapper<T, sizeof(T)>::Swap(v); }
	template<class T> void ByteSwapBEtoCPU(T &v) { }
	template<class T> void ByteSwapCPUtoLE(T &v) { TByteSwapper<T, sizeof(T)>::Swap(v); }
	template<class T> void ByteSwapCPUtoBE(T &v) { }

#else
	#error "CPU endian not defined"
#endif
}

#endif
