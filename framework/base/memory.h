// ----------------------------------------------------------------
// File: memory.h
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#ifndef _FRAMEWORK_MEMORY_
#define _FRAMEWORK_MEMORY_

#include <foo/base/base.h>

namespace NFramework
{

	// ----------------------------------------------------------------
	// Name:		Bit
	// Description: None
	// ----------------------------------------------------------------
	template <typename T>
	inline int8 Bit(T _Value,uint8 _BitNumber)
	{
		return (_Value & (1l << _BitNumber)) ? 1 : 0;
	}

	// ----------------------------------------------------------------
	// Name:		BitSet
	// Description: None
	// ----------------------------------------------------------------
	template <typename T>
	inline bool BitSet(T _Value,uint8 _BitNumber)
	{
		return (_Value & (1l << _BitNumber)) != 0;
	}

	// ----------------------------------------------------------------
	// Name:		SetBit
	// Description: None
	// ----------------------------------------------------------------
	template <typename T>
	inline void SetBit(T &_Value,uint8 _BitNumber)
	{
		_Value |= (1l << _BitNumber);
	}

	// ----------------------------------------------------------------
	// Name:		ClearBit
	// Description: None
	// ----------------------------------------------------------------
	template <typename T>
	inline void ClearBit(T &_Value,uint8 _BitNumber)
	{
		_Value &= ~(1l << _BitNumber);
	}

}

#endif
