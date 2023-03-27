// ----------------------------------------------------------------
// File: globalfunctions.h
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#pragma once

// ----------------------------------------------------------------
// Function:	FMin
// Description: Min of two values
// ----------------------------------------------------------------
template <typename T0, typename T1> constexpr T0 FMin(T0 x, T1 y) { return x < y ? x : y; }

// ----------------------------------------------------------------
// Function:	FMax
// Description: Min of two values
// ----------------------------------------------------------------
template <typename T0, typename T1> constexpr T0 FMax(T0 x, T1 y) { return x > y ? x : y; }

// ----------------------------------------------------------------
// Function:	FMin
// Description: Min of three values
// ----------------------------------------------------------------
template <typename T0, typename T1, typename T2> constexpr T0 FMin(T0 x, T1 y, T2 z) { return FMin(FMin(x, y), z); }

// ----------------------------------------------------------------
// Function:	FMax
// Description: Max of three values
// ----------------------------------------------------------------
template <typename T0, typename T1, typename T2> constexpr T0 FMax(T0 x, T1 y, T2 z) { return FMax(FMax(x, y), z); }

// ----------------------------------------------------------------
// Function:	FClamp
// Description: Clamp value to the specified range
// ----------------------------------------------------------------
template <typename T0, typename T1, typename T2> constexpr T0 FClamp(T0 Value, T1 Min, T2 Max)
{
	if (Value > Max)
		return Max;
	else if (Value < Min)
		return Min;
	else
		return Value;
}

// ----------------------------------------------------------------
// Function:	FClampRef
// Description: Clamp value reference to the specified range
// ----------------------------------------------------------------
template <typename T0, typename T1, typename T2> void FClampRef(T0& rValue, T1 Min, T2 Max)
{
	if (rValue > Max)
		rValue = Max;
	else if (rValue < Min)
		rValue = Min;
}

// ----------------------------------------------------------------
// Function:	FClamp01
// Description: Clamp value to the range [0,1]
// ----------------------------------------------------------------
template <typename T> constexpr T FClamp01(T Value)
{
	if (Value < T(0))
		return T(0);
	else if (Value > T(1))
		return T(1);
	return Value;
}

// ----------------------------------------------------------------
// Function:	FAlignUp
// Description: Align value to nearest greater multiple of Alignment
// ----------------------------------------------------------------
template <typename T> constexpr T FAlignUp(T Value, int Alignment) { return (Value + (Alignment-1)) & ~(Alignment-1); }

// ----------------------------------------------------------------
// Function:	FAlignDown
// Description: Align value to nearest lesser multiple of Alignment
// ----------------------------------------------------------------
template <typename T> constexpr T FAlignDown(T Value, int Alignment) { return Value & ~(Alignment-1); }

// ----------------------------------------------------------------
// Function:	FAlignedTo16
// Description: Returns true if the given pointer is 16 byte aligned
// ----------------------------------------------------------------
F_INLINE bool FAlignedTo16(void* pPtr) { return (pint(pPtr) & 15) == 0; }

// ----------------------------------------------------------------
// Function:	FRValueCast
// Description: Cast reference to rvalue reference
// ----------------------------------------------------------------
template <typename T> constexpr T&& FRValueCast(T& Value) { return static_cast<T&&>(Value); }

// ----------------------------------------------------------------
// Function:	FPlacementNew
// Description: N/A
// ----------------------------------------------------------------
template <typename T>
F_INLINE T* FPlacementNew(void* pWhere)
{
#	pragma push_macro("new")
#	undef new
	return new (pWhere) T;
#	pragma pop_macro("new")
}

// ----------------------------------------------------------------
// Function:	FPlacementNew
// Description: N/A
// ----------------------------------------------------------------
template <typename T>
F_INLINE T* FPlacementNew(void* pWhere, T&& DefaultValue)
{
#	pragma push_macro("new")
#	undef new
	return new (pWhere) T(FRValueCast(DefaultValue));
#	pragma pop_macro("new")
}

// ----------------------------------------------------------------
// Function:	FPlacementNew
// Description: N/A
// ----------------------------------------------------------------
template <typename T>
F_INLINE T* FPlacementNew(void* pWhere, const T& DefaultValue)
{
#	pragma push_macro("new")
#	undef new
	return new (pWhere) T(DefaultValue);
#	pragma pop_macro("new")
}

// ----------------------------------------------------------------
// Function:	FCopyConstruct
// Description: Copy construct source to destination
// ----------------------------------------------------------------
template <typename T> F_INLINE void FCopyConstruct(T& rDst, const T& Src) { FPlacementNew(&rDst, Src); }

// ----------------------------------------------------------------
// Function:	FMoveConstruct
// Description: Move construct source to destination
// ----------------------------------------------------------------
template <typename T> F_INLINE void FMoveConstruct(T& rDst, T& rSrc) { FPlacementNew(&rDst, FRValueCast(rSrc)); }

// ----------------------------------------------------------------
// Function:	FDestruct
// Description: Destruct object
// ----------------------------------------------------------------
template <typename T> F_INLINE void FDestruct(T& rObject) { rObject.~T(); }

// ----------------------------------------------------------------
// Function:	FMove
// Description: Move source to destination
// ----------------------------------------------------------------
template <typename T> F_INLINE void FMove(T& rDst, T& rSrc) { rDst = FRValueCast(rSrc); }

// ----------------------------------------------------------------
// Function:	FSwap
// Description: Swap two values
// ----------------------------------------------------------------
template <typename T> F_INLINE void FSwap(T& a, T& b)
{
	auto c{ FRValueCast(a) };
	FMove(a, b);
	FMove(b, c);
}

// ----------------------------------------------------------------
// Function:	FExchange
// Description: Exchange value and return the old value
// ----------------------------------------------------------------
template <typename T1, typename T2> F_INLINE T1 FExchange(T1& a, const T2& b)
{
	const auto c{ FRValueCast(a) };
	a = b;
	return c;
}

// ----------------------------------------------------------------
// Function:	FSafeCast
// Description: N/A
// ----------------------------------------------------------------
template <typename T0, typename T1>
F_INLINE T0* FSafeCast(T1* pObject)
{
#if defined F_NATIVE_RTTI
	if (pObject != nullptr)
	{
		T0* pCasted = dynamic_cast<T0*>(pObject);
		F_ASSERT_MSG(pCasted != nullptr, "Invalid FSafeCast");
		return pCasted;
	}
	else
		return nullptr;
#else
	return static_cast<T0*>(pObject);
#endif
}
