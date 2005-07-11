// ----------------------------------------------------------------
// File: func.h
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#ifndef _FRAMEWORK_FUNC_
#define _FRAMEWORK_FUNC_

namespace NFramework
{

	// ----------------------------------------------------------------
	// Name:		Swap
	// Description: None
	// ----------------------------------------------------------------
	template <typename T>
	inline void Swap(T &_rA, T &_rB)
	{
		T C	= _rA;
		_rA	= _rB;
		_rB	= C;
	}

	// ----------------------------------------------------------------
	// Name:		Swap
	// Description: None
	// ----------------------------------------------------------------
	template <>
	inline void Swap<long>(long &_rA, long &_rB)
	{
		_rA ^= _rB ^= _rA ^= _rB;
	}

	// ----------------------------------------------------------------
	// Name:		Swap
	// Description: None
	// ----------------------------------------------------------------
	template <>
	inline void Swap<int>(int &_rA, int &_rB)
	{
		_rA ^= _rB ^= _rA ^= _rB;
	}

}

#endif
