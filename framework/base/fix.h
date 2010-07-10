// ----------------------------------------------------------------
// File: fix32.h
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#ifndef FRAMEWORK_FIX_H
#define FRAMEWORK_FIX_H

#include "base.h"
#include "libc.h"

const int 	FIX_FRACBITS 	= 12;
const int 	FIX_FRACMASK 	= (1<<FIX_FRACBITS)-1;
const int32 FIX_MAX			= 0x7FFFFFFF;
const int32 FIX_ONE			= 1 << FIX_FRACBITS;

#define float2fix(f)		fix32(int32(FIX_ONE * f))

// int32 fixed point class
class fix32
{
public:
	F_FORCEINLINE fix32()													{ }
	F_FORCEINLINE fix32(const fix32& f)										{ n = f.n; }
	F_FORCEINLINE fix32(const int32 f)										{ n = f; }

	F_FORCEINLINE void operator += (int i)									{ n += i; }
	F_FORCEINLINE void operator += (const fix32& f)							{ n += f.n; }
	F_FORCEINLINE void operator -= (const int i)							{ n -= i; }
	F_FORCEINLINE void operator -= (const fix32& f)							{ n -= f.n; }
	F_FORCEINLINE void operator *= (const int i)							{ n *= i; }
	F_FORCEINLINE void operator *= (const fix32& f)							{ n = (int64)n * f.n >> FIX_FRACBITS; }
	F_FORCEINLINE void operator /= (const int i)							{ n = n / i; }
	F_FORCEINLINE void operator /= (const fix32& f)							{ n = ((int64)n<<FIX_FRACBITS)/f.n; }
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
	F_FORCEINLINE fix32 operator * (const fix32& f)					const	{ fix32 a; a.n = (int64)n * f.n >> FIX_FRACBITS; return a; }
	F_FORCEINLINE fix32 operator / (const fix32& f)					const	{ fix32 a; a.n = ((int64)n<<FIX_FRACBITS)/f.n; return a; }
	F_FORCEINLINE fix32 operator >> (const int i)					const	{ fix32 a; a.n = n >> i; return a; }
	F_FORCEINLINE fix32 operator << (const int i)					const	{ fix32 a; a.n = n << i; return a; }

	F_FORCEINLINE friend fix32 operator + (const fix32& f, const int i)		{ fix32 a; a.n = f.n + i; return a; }
	F_FORCEINLINE friend fix32 operator + (const int i, const fix32& f)		{ fix32 a; a.n = f.n + i; return a; }
	F_FORCEINLINE friend fix32 operator - (const fix32& f, const int i) 	{ fix32 a; a.n = f.n - i; return a; }
	F_FORCEINLINE friend fix32 operator - (const int i, const fix32& f) 	{ fix32 a; a.n = i - f.n; return a; }
	F_FORCEINLINE friend fix32 operator * (const fix32& f, const int i) 	{ fix32 a; a.n = f.n * i; return a; }
	F_FORCEINLINE friend fix32 operator * (const int i, const fix32& f) 	{ fix32 a; a.n = f.n * i; return a; }
	F_FORCEINLINE friend fix32 operator / (const fix32& f, const int i) 	{ fix32 a; a.n = ((int64)f.n<<FIX_FRACBITS)/i; return a; }
	F_FORCEINLINE friend fix32 operator / (const int i, const fix32& f) 	{ fix32 a; a.n = ((int64)i<<2*FIX_FRACBITS)/f.n; return a; }

	F_FORCEINLINE int32 GetInt()									const	{ return (n + FIX_ONE/2) >> FIX_FRACBITS; }
	F_FORCEINLINE int32 GetFrac()									const	{ return n & FIX_FRACMASK; }
	F_FORCEINLINE float GetFloat()									const	{ return n * (1.0f/float(1<<FIX_FRACBITS)); }

	int32 n;
};

const fix32 FIX_PI = float2fix(3.141592f);

inline fix32 FAbs(const fix32& f)
{
	return (int32)FAbs(f.n);
}

//inline fix32 FSqrt(const fix32& f)
//{
//	return FSqrt(f.n);
//}

#endif
