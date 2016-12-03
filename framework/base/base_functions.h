// ----------------------------------------------------------------
// File: base_functions.h
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#pragma once

// ----------------------------------------------------------------
// Function:	FMin
// Description: Min of two values
// ----------------------------------------------------------------
template <typename T0, typename T1> F_FORCEINLINE T0 FMin(T0 x, T1 y) { return (x <= y ? x : y); }

// ----------------------------------------------------------------
// Function:	FMax
// Description: Min of two values
// ----------------------------------------------------------------
template <typename T0, typename T1> F_FORCEINLINE T0 FMax(T0 x, T1 y) { return (x >= y ? x : y); }

// ----------------------------------------------------------------
// Function:	FMin
// Description: Min of three values
// ----------------------------------------------------------------
template <typename T0, typename T1, typename T2> F_FORCEINLINE T0 FMin(T0 x, T1 y, T2 z) { return FMin(FMin(x, y), z); }

// ----------------------------------------------------------------
// Function:	FMax
// Description: Max of three values
// ----------------------------------------------------------------
template <typename T0, typename T1, typename T2> F_FORCEINLINE T0 FMax(T0 x, T1 y, T2 z) { return FMax(FMax(x, y), z); }

// ----------------------------------------------------------------
// Function:	FClamp
// Description: Clamp value to the specified range
// ----------------------------------------------------------------
template <typename T0, typename T1, typename T2> F_FORCEINLINE T0 FClamp(T0 Value, T1 Min, T2 Max) { return Value < Min ? Min : (Value > Max ? Max : Value); }

// ----------------------------------------------------------------
// Function:	FClamp01
// Description: Clamp value to the range [0,1]
// ----------------------------------------------------------------
template <typename T> F_FORCEINLINE T FClamp01(T Value) { return Value < (T)0 ? (T)0 : (Value > (T)1 ? (T)1 : Value); }

// ----------------------------------------------------------------
// Function:	FAlignUp
// Description: Align value to nearest greater multiple of Alignment
// ----------------------------------------------------------------
template <typename T> F_FORCEINLINE T FAlignUp(T Value, int Alignment) { return (Value + (Alignment-1)) & ~(Alignment-1); }

// ----------------------------------------------------------------
// Function:	FAlignDown
// Description: Align value to nearest lesser multiple of Alignment
// ----------------------------------------------------------------
template <typename T> F_FORCEINLINE T FAlignDown(T Value, int Alignment) { return Value & ~(Alignment-1); }

// ----------------------------------------------------------------
// Function:	FSwap
// Description: Swap two values
// ----------------------------------------------------------------
template <typename T> F_FORCEINLINE void FSwap(T& a, T& b) { T c = a; a = b; b = c; }

// ----------------------------------------------------------------
// Function:	FExchange
// Description: Exchange value and return the old value
// ----------------------------------------------------------------
template <typename T1, typename T2> F_FORCEINLINE T1 FExchange(T1& a, const T2& b) { T1 c = a; a = b; return c; }

// ----------------------------------------------------------------
// Function:	FSafeCast
// Description: N/A
// ----------------------------------------------------------------
template <typename T0, typename T1> F_FORCEINLINE T0* FSafeCast(T1* pObject)
{
#if defined F_NATIVE_RTTI
	if (pObject != nullptr)
	{
		T0* pCasted = dynamic_cast<T0*>(pObject);
		F_ASSERT2(pCasted != nullptr, "Invalid FSafeCast");
		return pCasted;
	}
	else
		return nullptr;
#else
	return static_cast<T0*>(pObject);
#endif
}
