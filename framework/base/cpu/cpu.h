// ----------------------------------------------------------------
// File: cpu.h
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#pragma once

#include "datatypes.h"

#if defined F_DISALLOW_COPY_AND_ASSIGN
#	include "cpu_cl.h"
#elif defined F_COMPILER_GCC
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
		T Copy = rValue;

		int8* pSrc = (int8*)&Copy + TSIZE - 1;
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
		uint16 Tmp = *(uint16*)&rValue;
		Tmp = FByteSwap16(Tmp);
		rValue = *(T*)&Tmp;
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
		uint32 Tmp = *(uint32*)&rValue;
		Tmp = FByteSwap32(Tmp);
		rValue = *(T*)&Tmp;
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
		uint64 Tmp = *(uint64*)&rValue;
		Tmp = FByteSwap64(Tmp);
		rValue = *(T*)&Tmp;
	}
};

#if defined F_CPU_ENDIAN_LITTLE
	template<class T> F_FORCEINLINE void FByteSwapLEtoCPU(T& v) { }
	template<class T> F_FORCEINLINE void FByteSwapBEtoCPU(T& v) { FByteSwapUtil<T, sizeof(T)>::Swap(v); }
	template<class T> F_FORCEINLINE void FByteSwapCPUtoLE(T& v) { }
	template<class T> F_FORCEINLINE void FByteSwapCPUtoBE(T& v) { FByteSwapUtil<T, sizeof(T)>::Swap(v); }
#elif defined F_CPU_ENDIAN_BIG
	template<class T> F_FORCEINLINE void FByteSwapLEtoCPU(T& v) { FByteSwapUtil<T, sizeof(T)>::Swap(v); }
	template<class T> F_FORCEINLINE void FByteSwapBEtoCPU(T& v) { }
	template<class T> F_FORCEINLINE void FByteSwapCPUtoLE(T& v) { FByteSwapUtil<T, sizeof(T)>::Swap(v); }
	template<class T> F_FORCEINLINE void FByteSwapCPUtoBE(T& v) { }
#else
#	error "CPU endian not defined"
#endif

// ----------------------------------------------------------------
// Class:		FAtomic
// Description: Atomic object
// ----------------------------------------------------------------
template <typename T>
class FAtomic
{
public:
	FAtomic()									{ FAtomicExchange(m_Value, 0); }
	FAtomic(T v)								{ FAtomicExchange(m_Value, v); }

	FAtomic<T> Add(T v)							{ return FAtomicAdd(m_Value, v); }
	FAtomic<T> Sub(T v)							{ return FAtomicSub(m_Value, v); }
	FAtomic<T> Increment()						{ return FAtomicIncrement(m_Value); }
	FAtomic<T> Decrement()						{ return FAtomicDecrement(m_Value); }
	FAtomic<T> Exchange(T v)					{ return FAtomicExchange(m_Value, v); }
	FAtomic<T> CompareExchange(T Cmp, T Val)	{ return FAtomicCompareExchange(m_Value, Cmp, Val); }

	operator T () const							{ return m_Value; }

private:
	T m_Value;
};
