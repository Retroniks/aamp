// ----------------------------------------------------------------
// File: globalfunctions.h
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#pragma once

#include <type_traits>
#include "types/concepts.h"

// ----------------------------------------------------------------
// Function:	FMin
// Description:	Min of two values
// ----------------------------------------------------------------
template <typename T> F_INLINE constexpr T FMin(T x, T y) noexcept { return x < y ? x : y; }

// ----------------------------------------------------------------
// Function:	FMax
// Description:	Min of two values
// ----------------------------------------------------------------
template <typename T> F_INLINE constexpr T FMax(T x, T y) noexcept { return x > y ? x : y; }

// ----------------------------------------------------------------
// Function:	FMin3
// Description:	Min of three values
// ----------------------------------------------------------------
template <typename T> F_INLINE constexpr T FMin3(T x, T y, T z) noexcept { return FMin(FMin(x, y), z); }

// ----------------------------------------------------------------
// Function:	FMax3
// Description:	Max of three values
// ----------------------------------------------------------------
template <typename T> F_INLINE constexpr T FMax3(T x, T y, T z) noexcept { return FMax(FMax(x, y), z); }

// ----------------------------------------------------------------
// Function:	FClamp
// Description:	Clamp value to the specified range
// ----------------------------------------------------------------
template <typename T>
F_INLINE constexpr T FClamp(T Value, T Min, T Max) noexcept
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
// Description:	Clamp value reference to the specified range
// ----------------------------------------------------------------
template <typename T>
F_INLINE void FClampRef(T& rValue, T Min, T Max) noexcept
{
	if (rValue > Max)
		rValue = Max;
	else if (rValue < Min)
		rValue = Min;
}

// ----------------------------------------------------------------
// Function:	FClamp01
// Description:	Clamp value to the range [0,1]
// ----------------------------------------------------------------
template <typename T>
F_INLINE constexpr T FClamp01(T Value) noexcept
{
	if (Value < T(0))
		return T(0);
	else if (Value > T(1))
		return T(1);
	return Value;
}

// ----------------------------------------------------------------
// Function:	FAlignUp
// Description:	Align value to nearest greater multiple of Alignment
// ----------------------------------------------------------------
template <FConcept::Integral T>
F_INLINE constexpr T FAlignUp(T Value, int Alignment) noexcept
{
	return (Value + (Alignment - 1)) & ~(Alignment - 1);
}

// ----------------------------------------------------------------
// Function:	FAlignDown
// Description:	Align value to nearest lesser multiple of Alignment
// ----------------------------------------------------------------
template <FConcept::Integral T>
F_INLINE constexpr T FAlignDown(T Value, int Alignment) noexcept
{
	return Value & ~(Alignment - 1);
}

// ----------------------------------------------------------------
// Function:	FIsAligned
// Description:	Returns true if the given pointer is aligned to the specified alignment
// ----------------------------------------------------------------
template <int Alignment>
F_INLINE bool FIsAligned(void* pPtr) noexcept
{
	static_assert((Alignment & (Alignment - 1)) == 0, "Alignment must be a power of two");
	return (pint(pPtr) & (Alignment - 1)) == 0;
}

// ----------------------------------------------------------------
// Function:	FMove
// Description:	Equivalent to std::move
// ----------------------------------------------------------------
template <typename T>
F_INLINE constexpr std::remove_reference_t<T>&& FMove(T&& Value) noexcept
{
	return static_cast<std::remove_reference_t<T>&&>(Value);
}

// ----------------------------------------------------------------
// Function:	FPlacementNew
// Description:	N/A
// ----------------------------------------------------------------
template <typename T>
F_INLINE T* FPlacementNew(void* pWhere) noexcept
{
#	pragma push_macro("new")
#	undef new
	return new (pWhere) T;
#	pragma pop_macro("new")
}

// ----------------------------------------------------------------
// Function:	FPlacementNew
// Description:	N/A
// ----------------------------------------------------------------
template <typename T>
F_INLINE T* FPlacementNew(void* pWhere, T&& DefaultValue) noexcept
{
#	pragma push_macro("new")
#	undef new
	return new (pWhere) T(FMove(DefaultValue));
#	pragma pop_macro("new")
}

// ----------------------------------------------------------------
// Function:	FPlacementNew
// Description:	N/A
// ----------------------------------------------------------------
template <typename T>
F_INLINE T* FPlacementNew(void* pWhere, const T& DefaultValue) noexcept
{
#	pragma push_macro("new")
#	undef new
	return new (pWhere) T(DefaultValue);
#	pragma pop_macro("new")
}

// ----------------------------------------------------------------
// Function:	FPlacementNew
// Description:	Construct in-place forwarding arbitrary constructor args
// ----------------------------------------------------------------
template <typename T, typename... TArgs>
F_INLINE T* FPlacementNew(void* pWhere, TArgs&&... Args) noexcept
{
#	pragma push_macro("new")
#	undef new
	return new (pWhere) T(static_cast<TArgs&&>(Args)...);
#	pragma pop_macro("new")
}

// ----------------------------------------------------------------
// Function:	FCopyConstruct
// Description:	Copy construct source to destination
// ----------------------------------------------------------------
template <typename T> F_INLINE void FCopyConstruct(T& rDst, const T& Src) noexcept { FPlacementNew(&rDst, Src); }

// ----------------------------------------------------------------
// Function:	FCopyConstruct
// Description:	Copy construct source to destination pointer
// ----------------------------------------------------------------
template <typename T> F_INLINE void FCopyConstruct(void* pStorage, const T& Src) noexcept { FPlacementNew(pStorage, Src); }

// ----------------------------------------------------------------
// Function:	FMoveConstruct
// Description:	Move construct source to destination
// ----------------------------------------------------------------
template <typename T> F_INLINE void FMoveConstruct(T& rDst, T& rSrc) noexcept { FPlacementNew(&rDst, FMove(rSrc)); }

// ----------------------------------------------------------------
// Function:	FMoveConstruct
// Description:	Move construct source to destination pointer
// ----------------------------------------------------------------
template <typename T> F_INLINE void FMoveConstruct(void* pStorage, T& rSrc) noexcept { FPlacementNew(pStorage, FMove(rSrc)); }

// ----------------------------------------------------------------
// Function:	FDestruct
// Description:	Destruct object
// ----------------------------------------------------------------
template <typename T> F_INLINE void FDestruct(T& rObject) noexcept { rObject.~T(); }

// ----------------------------------------------------------------
// Function:	FSwap
// Description:	Swap two values
// ----------------------------------------------------------------
template <typename T> 
F_INLINE void FSwap(T& a, T& b) noexcept
{
	auto c{ FMove(a) };
	a = FMove(b);
	b = FMove(c);
}

// ----------------------------------------------------------------
// Function:	FExchange
// Description:	Exchange value and return the old value
// ----------------------------------------------------------------
template <typename T1, typename T2>
F_INLINE T1 FExchange(T1& a, const T2& b) noexcept
{
	const auto c{ FMove(a) };
	a = b;
	return c;
}

// ----------------------------------------------------------------
// Function:	FSafeCast
// Description:	N/A
// ----------------------------------------------------------------
template <typename T0, typename T1>
F_INLINE T0* FSafeCast(T1* pObject) noexcept
{
#if defined F_NO_RTTI
	return static_cast<T0*>(pObject);
#else
	if (pObject != nullptr)
	{
		T0* pCasted = dynamic_cast<T0*>(pObject);
		F_ASSERT_MSG(pCasted != nullptr, "Invalid FSafeCast");
		return pCasted;
	}
	else
		return nullptr;
#endif
}

// ----------------------------------------------------------------
// Function:	FTruncateCast
// Description:	N/A
// ----------------------------------------------------------------
template <typename TTo, typename TFrom>
F_INLINE TTo FTruncateCast(const TFrom& Value) noexcept
{
	const TTo Casted = static_cast<TTo>(Value);
	F_ASSERT_MSG(static_cast<TFrom>(Casted) == Value, "Truncate cast failed");
	return Casted;
}
