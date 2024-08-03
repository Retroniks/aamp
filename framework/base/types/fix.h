// ----------------------------------------------------------------
// File: fix.h
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#pragma once

#include <framework/base/base.h>
#include <framework/base/math/math.h>

// ----------------------------------------------------------------
// Class:		FFixedPoint
// Description: Fixed-point number
// ----------------------------------------------------------------
template <typename T, typename TBig, T TFractionBits>
class FFixedPoint
{
	static_assert(sizeof(TBig) >= sizeof(T));
	static_assert(std::is_signed<T>() == std::is_signed<TBig>());
	static_assert(sizeof(T) * 8 > TFractionBits);

public:
	static constexpr T FRACTION_BITS = TFractionBits;
	static constexpr T ONE = T{1} << TFractionBits;
	static constexpr T HALF = ONE >> 1;
	static constexpr T NEGATIVE_ONE = T(-1) << TFractionBits;
	static constexpr T FRACTION_MASK = ONE - 1;
	static constexpr T INTEGER_MASK = ~FRACTION_MASK;

	F_INLINE FFixedPoint() { }
	F_INLINE constexpr FFixedPoint(const FFixedPoint& v) { x = v.x; }
	F_INLINE constexpr FFixedPoint(const T v) { x = v << TFractionBits; }
	F_INLINE constexpr FFixedPoint(const fp32 v) { x = T(ONE * v); }
	F_INLINE constexpr FFixedPoint(const fp64 v) { x = T(ONE * v); }

	template <typename T2, typename TBig2, T2 TFractionBits2>
	F_INLINE constexpr explicit FFixedPoint(const FFixedPoint<T2, TBig2, TFractionBits2>& From);

	F_INLINE void operator += (int i) { x += i << TFractionBits; }
	F_INLINE void operator += (const FFixedPoint& f) { x += f.x; }
	F_INLINE void operator -= (const int i) { x -= i << TFractionBits; }
	F_INLINE void operator -= (const FFixedPoint& f) { x -= f.x; }
	F_INLINE void operator *= (const int i) { x *= i; }
	F_INLINE void operator *= (const FFixedPoint& f) { x = T(TBig(x) * TBig(f.x) >> TFractionBits); }
	F_INLINE void operator /= (const int i) { x = x / i; }
	F_INLINE void operator /= (const FFixedPoint& f) { x = T((TBig(x) << TFractionBits) / TBig(f.x)); }
	F_INLINE void operator >>= (const int i) { x >>= i; }
	F_INLINE void operator <<= (const int i) { x <<= i; }

	F_INLINE bool operator == (const FFixedPoint& f) const { return x == f.x; }
	F_INLINE bool operator != (const FFixedPoint& f) const { return x != f.x; }
	F_INLINE bool operator >= (const FFixedPoint& f) const { return x >= f.x; }
	F_INLINE bool operator <= (const FFixedPoint& f) const { return x <= f.x; }
	F_INLINE bool operator >  (const FFixedPoint& f) const { return x > f.x; }
	F_INLINE bool operator <  (const FFixedPoint& f) const { return x < f.x; }
	F_INLINE FFixedPoint operator = (const FFixedPoint& f) { x = f.x; return *this; }

	F_INLINE FFixedPoint operator - () const { FFixedPoint a; a.x = -x; return a; }
	F_INLINE FFixedPoint operator + (const FFixedPoint& f) const { FFixedPoint a; a.x = x + f.x; return a; }
	F_INLINE FFixedPoint operator - (const FFixedPoint& f) const { FFixedPoint a; a.x = x - f.x; return a; }
	F_INLINE FFixedPoint operator * (const FFixedPoint& f) const { FFixedPoint a; a.x = T(TBig(x) * TBig(f.x) >> TFractionBits); return a; }
	F_INLINE FFixedPoint operator / (const FFixedPoint& f) const { FFixedPoint a; a.x = T((TBig(x) << TFractionBits) / f.x); return a; }
	F_INLINE FFixedPoint operator >> (const int i) const { FFixedPoint a; a.x = x >> i; return a; }
	F_INLINE FFixedPoint operator << (const int i) const { FFixedPoint a; a.x = x << i; return a; }

	F_INLINE friend FFixedPoint operator + (const FFixedPoint& f, const int i) { FFixedPoint a; a.x = f.x + (i << TFractionBits); return a; }
	F_INLINE friend FFixedPoint operator + (const int i, const FFixedPoint& f) { FFixedPoint a; a.x = f.x + (i << TFractionBits); return a; }
	F_INLINE friend FFixedPoint operator - (const FFixedPoint& f, const int i) { FFixedPoint a; a.x = f.x - (i << TFractionBits); return a; }
	F_INLINE friend FFixedPoint operator - (const int i, const FFixedPoint& f) { FFixedPoint a; a.x = (i << TFractionBits) - f.x; return a; }
	F_INLINE friend FFixedPoint operator * (const FFixedPoint& f, const int i) { FFixedPoint a; a.x = f.x * i; return a; }
	F_INLINE friend FFixedPoint operator * (const int i, const FFixedPoint& f) { FFixedPoint a; a.x = f.x * i; return a; }
	F_INLINE friend FFixedPoint operator / (const FFixedPoint& f, const int i) { FFixedPoint a; a.x = f.x / i; return a; }
	F_INLINE friend FFixedPoint operator / (const int i, const FFixedPoint& f) { FFixedPoint a; a.x = T((TBig(i) << (2 * TFractionBits)) / TBig(f.x)); return a; }

	F_INLINE explicit operator T () const;
	F_INLINE explicit operator fp32 () const { return x * (1.0f / ONE); }
	F_INLINE explicit operator fp64 () const { return x * (1.0 / ONE); }

	T x;
};

// ----------------------------------------------------------------
// Namespace:	FMath
// Description: N/A
// ----------------------------------------------------------------
namespace FMath
{
	// ----------------------------------------------------------------
	// Function:	Abs
	// Description: N/A
	// ----------------------------------------------------------------
	template <typename T, typename TBig, T TFractionBits>
	F_INLINE FFixedPoint<T, TBig, TFractionBits> Abs(const FFixedPoint<T, TBig, TFractionBits>& f)
	{
		FFixedPoint<T, TBig, TFractionBits> r;
		r.x = std::abs(f.x);
		return r;
	}

	// ----------------------------------------------------------------
	// Function:	Sign
	// Description: N/A
	// ----------------------------------------------------------------
	template <typename T, typename TBig, T TFractionBits>
	F_INLINE FFixedPoint<T, TBig, TFractionBits> Sign(const FFixedPoint<T, TBig, TFractionBits>& f)
	{
		FFixedPoint<T, TBig, TFractionBits> r;
		if constexpr (std::is_signed<T>())
		{
			r.x = f.x >= 0 ? FFixedPoint<T, TBig, TFractionBits>::ONE : FFixedPoint<T, TBig, TFractionBits>::NEGATIVE_ONE;
		}
		else
		{
			r.x = FFixedPoint<T, TBig, TFractionBits>::ONE;
		}
		return r;
	}

	// ----------------------------------------------------------------
	// Function:	Trunc
	// Description: N/A
	// ----------------------------------------------------------------
	template <typename T, typename TBig, T TFractionBits>
	F_INLINE FFixedPoint<T, TBig, TFractionBits> Trunc(const FFixedPoint<T, TBig, TFractionBits>& f)
	{
		FFixedPoint<T, TBig, TFractionBits> r;
		if constexpr (std::is_signed<T>())
		{
			if (f.x >= 0)
				r.x = f.x & FFixedPoint<T, TBig, TFractionBits>::INTEGER_MASK;
			else
				r.x = -(-f.x & FFixedPoint<T, TBig, TFractionBits>::INTEGER_MASK);
		}
		else
		{
			r.x = f.x & FFixedPoint<T, TBig, TFractionBits>::INTEGER_MASK;
		}
		return r;
	}

	// ----------------------------------------------------------------
	// Function:	Frac
	// Description: N/A
	// ----------------------------------------------------------------
	template <typename T, typename TBig, T TFractionBits>
	F_INLINE FFixedPoint<T, TBig, TFractionBits> Frac(const FFixedPoint<T, TBig, TFractionBits>& f)
	{
		FFixedPoint<T, TBig, TFractionBits> r;
		if constexpr (std::is_signed<T>())
		{
			if (f.x >= 0)
				r.x = f.x & FFixedPoint<T, TBig, TFractionBits>::FRACTION_MASK;
			else
				r.x = -(-f.x & FFixedPoint<T, TBig, TFractionBits>::FRACTION_MASK);
		}
		else
		{
			r.x = f.x & FFixedPoint<T, TBig, TFractionBits>::FRACTION_MASK;
		}
		return r;
	}

	// ----------------------------------------------------------------
	// Function:	Ceil
	// Description: N/A
	// ----------------------------------------------------------------
	template <typename T, typename TBig, T TFractionBits>
	F_INLINE FFixedPoint<T, TBig, TFractionBits> Ceil(const FFixedPoint<T, TBig, TFractionBits>& f)
	{
		FFixedPoint<T, TBig, TFractionBits> r;
		r.x = (f.x + FFixedPoint<T, TBig, TFractionBits>::FRACTION_MASK) & FFixedPoint<T, TBig, TFractionBits>::INTEGER_MASK;
		return r;
	}

	// ----------------------------------------------------------------
	// Function:	Floor
	// Description: N/A
	// ----------------------------------------------------------------
	template <typename T, typename TBig, T TFractionBits>
	F_INLINE FFixedPoint<T, TBig, TFractionBits> Floor(const FFixedPoint<T, TBig, TFractionBits>& f)
	{
		FFixedPoint<T, TBig, TFractionBits> r;
		r.x = f.x & FFixedPoint<T, TBig, TFractionBits>::INTEGER_MASK;
		return r;
	}

	// ----------------------------------------------------------------
	// Function:	Round
	// Description: N/A
	// ----------------------------------------------------------------
	template <typename T, typename TBig, T TFractionBits>
	F_INLINE FFixedPoint<T, TBig, TFractionBits> Round(const FFixedPoint<T, TBig, TFractionBits>& f)
	{
		FFixedPoint<T, TBig, TFractionBits> r;
		if constexpr (std::is_signed<T>())
		{
			if (f.x >= 0)
				r.x = (f.x + FFixedPoint<T, TBig, TFractionBits>::HALF) & FFixedPoint<T, TBig, TFractionBits>::INTEGER_MASK;
			else
				r.x = -((FFixedPoint<T, TBig, TFractionBits>::HALF - f.x) & FFixedPoint<T, TBig, TFractionBits>::INTEGER_MASK);
		}
		else
		{
			r.x = (f.x + FFixedPoint<T, TBig, TFractionBits>::HALF) & FFixedPoint<T, TBig, TFractionBits>::INTEGER_MASK;
		}
		return r;
	}
}

// ----------------------------------------------------------------
// Class:		FFixedPoint::FFixedPoint
// Description: Cast from one fixed-point type to another
// ----------------------------------------------------------------
template <typename T, typename TBig, T TFractionBits>
template <typename T2, typename TBig2, T2 TFractionBits2>
F_INLINE constexpr FFixedPoint<T, TBig, TFractionBits>::FFixedPoint(const FFixedPoint<T2, TBig2, TFractionBits2>& From)
{
	if constexpr (TFractionBits != TFractionBits2)
	{
		const T2 IntegerPart = From.x >> FFixedPoint<T2, TBig2, TFractionBits2>::FRACTION_BITS;
		const T2 FractionPart = From.x & FFixedPoint<T2, TBig2, TFractionBits2>::MASK;

		x = T(IntegerPart) << TFractionBits;

		if constexpr (TFractionBits > TFractionBits2)
			x |= T(FractionPart) << T(TFractionBits - TFractionBits2);
		else
			x |= T(FractionPart) >> T(TFractionBits2 - TFractionBits);
	}
	else
	{
		x = From.x;
	}
}

// ----------------------------------------------------------------
// Function:	Truncate operator
// Description: N/A
// ----------------------------------------------------------------
template <typename T, typename TBig, T TFractionBits>
F_INLINE FFixedPoint<T, TBig, TFractionBits>::operator T () const
{
	return FMath::Trunc(*this).x >> FRACTION_BITS;
}

using fix16 = FFixedPoint<int16, int32, 8>;
using fix32 = FFixedPoint<int32, int64, 16>;
using fix64 = FFixedPoint<int64, int64, 32>;
using ufix16 = FFixedPoint<uint16, uint32, 8>;
using ufix32 = FFixedPoint<uint32, uint64, 16>;
using ufix64 = FFixedPoint<uint64, uint64, 32>;
