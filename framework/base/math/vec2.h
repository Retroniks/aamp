// ----------------------------------------------------------------
// File: vec2.h
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#pragma once

#include <framework/base/libc.h>
#include <framework/base/io/stream.h> // TODO: move all serialize functions to a seperate file

// ----------------------------------------------------------------
// Class:		FVector2
// Description: N/A
// ----------------------------------------------------------------
template <typename T>
class FVector2
{
public:
	F_FORCEINLINE FVector2()												{ x = y = 0; }
	F_FORCEINLINE FVector2(T a, T b)										{ x = a; y = b; }
	F_FORCEINLINE FVector2(const FVector2& a)								{ x = a.x; y = a.y; }
	F_FORCEINLINE explicit FVector2(T a)									{ x = a; y = a; }
	F_FORCEINLINE explicit FVector2(T* p)									{ x = *p++; y = *p; }
	template <class T2> explicit FVector2(const FVector2<T2>& a)			{ x = (T)a.x; y = (T)a.y; }

	F_FORCEINLINE bool operator == (const FVector2& a)				const	{ return (x == a.x && y == a.y); }
	F_FORCEINLINE bool operator != (const FVector2& a)				const	{ return (x != a.x || y != a.y); }
	F_FORCEINLINE void operator += (const FVector2& a)						{ x += a.x; y += a.y; }
	F_FORCEINLINE void operator -= (const FVector2& a)						{ x -= a.x; y -= a.y; }
	F_FORCEINLINE void operator *= (T a)									{ x *= a; y *= a; }
	F_FORCEINLINE void operator /= (T a)									{ T Rcp = 1/a; x *= Rcp; y *= Rcp; }
	F_FORCEINLINE const FVector2& operator = (const FVector2& a)			{ x = a.x; y = a.y; return *this; }

	F_FORCEINLINE T& operator [] (int i)									{ F_ASSERT(i >= 0 && i < 2); return *(&x + i);  }
	F_FORCEINLINE const T& operator [] (int i)						const	{ F_ASSERT(i >= 0 && i < 2); return *(&x + i);  }

	FVector2 operator - ()											const	{ return FVector2(-x, -y); }
	FVector2 operator + (const FVector2& a)							const	{ return FVector2(x + a.x, y + a.y); }
	FVector2 operator - (const FVector2& a)							const	{ return FVector2(x - a.x, y - a.y); }
	FVector2 operator * (const FVector2& a)							const	{ return FVector2(x * a.x, y * a.y); }
	FVector2 operator / (const FVector2& a)							const	{ return FVector2(x / a.x, y / a.y); }

	friend FVector2 operator * (const FVector2& a, const T& b)				{ return FVector2(a.x * b, a.y * b); }
	friend FVector2 operator * (const T& b, const FVector2& a)				{ return FVector2(a.x * b, a.y * b); }
	friend FVector2 operator / (const FVector2& a, const T& b)				{ return FVector2(a.x / b, a.y / b); }
	friend FInputStream& operator >> (FInputStream& s, FVector2& v)			{ return s >> v.x >> v.y; }
	friend FOutputStream& operator << (FOutputStream& s, const FVector2& v) { return s << v.x << v.y; }

	FVector2 Clamp(const FVector2& Min, const FVector2& Max) const;

	T GetLength()													const	{ return (T)FMath::Sqrt(x * x + y * y); }
	T GetLengthSqr()												const	{ return x * x + y * y; }
	T GetDistance(const FVector2& Other)							const	{ return (*this - Other).GetLength(); }
	T GetDistanceSqr(const FVector2& Other)							const	{ return (*this - Other).GetLengthSqr(); }
	FVector2 Project(const FVector2& Vector)						const	{ return Vector * (Dot(Vector) / Vector.GetLengthSqr()); }
	void Reflect(const FVector2& Normal)									{ *this = *this - 2 * Normal * Dot(Normal); }

	bool IsNormalized()												const	{ return FMath::Abs(GetLengthSqr() - 1) < 0.001f; }

	void Normalize()
	{
		T Length = (T)FMath::Sqrt(x * x + y * y);
		F_ASSERT(Length > 0);
		T LenghtRcp = 1 / Length;

		x *= LenghtRcp;
		y *= LenghtRcp;
	}

public:
	T x,y;
};

// ----------------------------------------------------------------
// Function:	Normalize
// Description: N/A
// ----------------------------------------------------------------
template <typename T>
F_FORCEINLINE FVector2<T> Normalize(const FVector2<T> &v)
{
	FVector2<T> Copy(v);
	Copy.Normalize();
	return Copy;
}

// ----------------------------------------------------------------
// Function:	Dot
// Description: N/A
// ----------------------------------------------------------------
template <typename T>
F_FORCEINLINE T Dot(const FVector2<T> &a, const FVector2<T> &b)
{
	return a.x*b.x + a.y*b.y;
}

// ----------------------------------------------------------------
// Function:	Clamp
// Description: N/A
// ----------------------------------------------------------------
template <typename T>
FVector2<T> FVector2<T>::Clamp(const FVector2<T>& Min, const FVector2<T>& Max) const
{
	return FVector2<T>(FClamp(x, Min.x, Max.x), FClamp(y, Min.y, Max.y));
}

// Type definitions
typedef FVector2<fp32>	vec2;
typedef FVector2<fp64>	dvec2;
typedef FVector2<int32>	ivec2;
typedef FVector2<int8>	bvec2;
typedef FVector2<uint8>	ubvec2;
