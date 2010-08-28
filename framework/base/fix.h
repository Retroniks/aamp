// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// File: fix32.h
//
// Copyright (C) Markus Buretorp
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

#ifndef FRAMEWORK_FIX_H
#define FRAMEWORK_FIX_H

#include "base.h"
#include "libc.h"

const int32	FIX32_FRACBITS 	= 16;
const int32	FIX32_FRACMASK 	= (1<<FIX32_FRACBITS)-1;

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Class:		fix32
// Description: 32-bit fixed point number
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
class fix32
{
public:
	F_FORCEINLINE fix32()													{ }
	F_FORCEINLINE fix32(const fix32& f)										{ n = f.n; }
	F_FORCEINLINE fix32(const int32 f)										{ n = f << FIX32_FRACBITS; }
	F_FORCEINLINE fix32(const fp32 f)										{ n = int32((1 << FIX32_FRACBITS) * f); }

	F_FORCEINLINE void operator += (int i)									{ n += i << FIX32_FRACBITS; }
	F_FORCEINLINE void operator += (const fix32& f)							{ n += f.n; }
	F_FORCEINLINE void operator -= (const int i)							{ n -= i << FIX32_FRACBITS; }
	F_FORCEINLINE void operator -= (const fix32& f)							{ n -= f.n; }
	F_FORCEINLINE void operator *= (const int i)							{ n *= i; }
	F_FORCEINLINE void operator *= (const fix32& f)							{ n = (int64)n * f.n >> FIX32_FRACBITS; }
	F_FORCEINLINE void operator /= (const int i)							{ n = n / i; }
	F_FORCEINLINE void operator /= (const fix32& f)							{ n = ((int64)n << FIX32_FRACBITS)/f.n; }
	F_FORCEINLINE void operator >>= (const int i)							{ n >>= i; }
	F_FORCEINLINE void operator <<= (const int i)							{ n <<= i; }

	F_FORCEINLINE bool operator == (const fix32& f)					const	{ return n == f.n; }
	F_FORCEINLINE bool operator != (const fix32& f)					const	{ return n != f.n; }
	F_FORCEINLINE bool operator >= (const fix32& f)					const	{ return n >= f.n; }
	F_FORCEINLINE bool operator <= (const fix32& f)					const	{ return n <= f.n; }
	F_FORCEINLINE bool operator >  (const fix32& f)					const	{ return n > f.n; }
	F_FORCEINLINE bool operator <  (const fix32& f)					const	{ return n < f.n; }
	F_FORCEINLINE fix32 operator = (const fix32& f)							{ n = f.n; return *this; }

	F_FORCEINLINE fix32 operator - ()								const	{ fix32 a; a.n = -n; return a; }
	F_FORCEINLINE fix32 operator + (const fix32& f)					const	{ fix32 a; a.n = n + f.n; return a; }
	F_FORCEINLINE fix32 operator - (const fix32& f)					const	{ fix32 a; a.n = n - f.n; return a; }
	F_FORCEINLINE fix32 operator * (const fix32& f)					const	{ fix32 a; a.n = (int64)n * f.n >> FIX32_FRACBITS; return a; }
	F_FORCEINLINE fix32 operator / (const fix32& f)					const	{ fix32 a; a.n = ((int64)n << FIX32_FRACBITS)/f.n; return a; }
	F_FORCEINLINE fix32 operator >> (const int i)					const	{ fix32 a; a.n = n >> i; return a; }
	F_FORCEINLINE fix32 operator << (const int i)					const	{ fix32 a; a.n = n << i; return a; }

	F_FORCEINLINE friend fix32 operator + (const fix32& f, const int i)		{ fix32 a; a.n = f.n + (i<<FIX32_FRACBITS); return a; }
	F_FORCEINLINE friend fix32 operator + (const int i, const fix32& f)		{ fix32 a; a.n = f.n + (i<<FIX32_FRACBITS); return a; }
	F_FORCEINLINE friend fix32 operator - (const fix32& f, const int i) 	{ fix32 a; a.n = f.n - (i<<FIX32_FRACBITS); return a; }
	F_FORCEINLINE friend fix32 operator - (const int i, const fix32& f) 	{ fix32 a; a.n = (i<<FIX32_FRACBITS) - f.n; return a; }
	F_FORCEINLINE friend fix32 operator * (const fix32& f, const int i) 	{ fix32 a; a.n = f.n * i; return a; }
	F_FORCEINLINE friend fix32 operator * (const int i, const fix32& f) 	{ fix32 a; a.n = f.n * i; return a; }
	F_FORCEINLINE friend fix32 operator / (const fix32& f, const int i) 	{ fix32 a; a.n = f.n/i; return a; }
	F_FORCEINLINE friend fix32 operator / (const int i, const fix32& f) 	{ fix32 a; a.n = ((int64)i<<2*FIX32_FRACBITS)/f.n; return a; }

	F_FORCEINLINE float GetFloat()									const	{ return n * (1.0f/float(1<<FIX32_FRACBITS)); }

	int32 n;
};

const fix32 FIX32_PI	= fix32(F_FP32_PI);
const fix32 FIX32_ONE	= fix32(1);
const fix32 FIX32_MAX	= fix32(F_INT32_MAX >> FIX32_FRACBITS);

F_FORCEINLINE fix32 FAbs(const fix32& f)
{
	fix32 r;
	r.n = (int32)FAbs(f.n);
	return r;
}

F_FORCEINLINE fix32 FSign(const fix32& f)
{
	return f.n > 0 ? 1 : -1;
}

F_FORCEINLINE fix32 FFrac(const fix32& f)
{
	fix32 r;
	r.n = f.n & FIX32_FRACMASK;
	return r;
}

F_FORCEINLINE fix32 FCeil(const fix32& f)
{
	fix32 r = f;
	r.n += FIX32_FRACMASK;
	r.n &= ~FIX32_FRACMASK;
	return r;
}

F_FORCEINLINE fix32 FFloor(const fix32& f)
{
	fix32 r = f;
	r.n &= ~FIX32_FRACMASK;
	return r;
}

F_FORCEINLINE fix32 FRound(fix32 f)
{
	return (f.n + (1<<FIX32_FRACBITS)/2) >> FIX32_FRACBITS;
}

F_FORCEINLINE int FTrunc(fix32 f)
{
	return f.n > 0 ? f.n >> FIX32_FRACBITS : (f.n + FIX32_FRACMASK) >> FIX32_FRACBITS;
}

F_FORCEINLINE int FRoundInt(fix32 f)
{
	return FRound(f).n >> FIX32_FRACBITS;
}

inline fix32 FSqrt(const fix32& f)
{
	fix32 r;
	r.n = (int32)FSqrt((fp64)(uint64(f.n) << FIX32_FRACBITS)); // bad float-int conversions
	return r;
}

#endif
