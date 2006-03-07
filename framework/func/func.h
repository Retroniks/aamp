// ----------------------------------------------------------------
// File: func.h
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#ifndef FRAMEWORK_FUNC
#define FRAMEWORK_FUNC

namespace NFramework
{

	// ----------------------------------------------------------------
	// Name:		Swap
	// Description: None
	// ----------------------------------------------------------------
	template <typename T>
	inline void Swap(T &a, T &b)
	{
		T c	= a;
		a	= b;
		b	= C;
	}

	// ----------------------------------------------------------------
	// Name:		Swap
	// Description: None
	// ----------------------------------------------------------------
	template <>
	inline void Swap<long>(long &a, long &b)
	{
		a ^= b ^= a ^= b;
	}

	// ----------------------------------------------------------------
	// Name:		Swap
	// Description: None
	// ----------------------------------------------------------------
	template <>
	inline void Swap<int>(int &a, int &b)
	{
		a ^= b ^= a ^= b;
	}

}

#endif
