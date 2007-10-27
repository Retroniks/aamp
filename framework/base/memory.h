// ----------------------------------------------------------------
// File: memory.h
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#ifndef FRAMEWORK_MEMORY
#define FRAMEWORK_MEMORY

#include <foo/base/base.h>

namespace NFramework
{
	// ----------------------------------------------------------------
	// Name:		IsBitSet
	// Description: None
	// ----------------------------------------------------------------
	template <typename T>
	inline bool BitSet(T Value, int BitNumber)
	{
		return (Value & (1l << BitNumber)) != 0;
	}

	// ----------------------------------------------------------------
	// Name:		SetBit
	// Description: None
	// ----------------------------------------------------------------
	template <typename T>
	inline void SetBit(T &Value, int BitNumber)
	{
		Value |= (1l << BitNumber);
	}

	// ----------------------------------------------------------------
	// Name:		ClearBit
	// Description: None
	// ----------------------------------------------------------------
	template <typename T>
	inline void ClearBit(T &Value, int BitNumber)
	{
		Value &= ~(1l << BitNumber);
	}
}

#endif
