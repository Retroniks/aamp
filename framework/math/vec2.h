// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// File: vec2.h
//
// Copyright (C) Markus Buretorp
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

#ifndef FRAMEWORK_MATH_VEC2
#define FRAMEWORK_MATH_VEC2

#include <framework/base/base.h>
#include <framework/base/libc.h>

namespace NFramework
{
	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	// Class:		TVector2
	// Description: N/A
	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	template <typename T>
	class TVector2
	{
	public:
		T x,y;

						TVector2()																	{ x = y = 0; }
		explicit		TVector2(T a)																{ x = a; y = a; }
		explicit		TVector2(T* p)																{ x = *p++; y = *p; }
						TVector2(const TVector2 &a)													{ x = a.x; y = a.y; }
						TVector2(T a, T b)															{ x = a; y = b; }

		bool			operator == (const TVector2 &a)										const	{ return (x == a.x && y == a.y); }
		bool			operator != (const TVector2 &a)										const	{ return (x != a.x || y != a.y); }
		const TVector2& operator =	(const TVector2 &a)												{ x = a.x; y = a.y; return *this; }
		void			operator += (const TVector2 &a)												{ x += a.x; y += a.y; }
		void			operator -= (const TVector2 &a)												{ x -= a.x; y -= a.y; }
		void			operator *= (T a)															{ x *= a; y *= a; }
		void			operator /= (T a)															{ x /= a; y /= a; }

		TVector2		operator - ()														const	{ return TVector2(-x, -y); }
		TVector2		operator + (const TVector2 &a)										const	{ return TVector2(x + a.x, y + a.y); }
		TVector2		operator - (const TVector2 &a)										const	{ return TVector2(x - a.x, y - a.y); }
		TVector2		operator * (const TVector2 &a)										const	{ return TVector2(x * a.x, y * a.y); }
		TVector2		operator / (const TVector2 &a)										const	{ return TVector2(x / a.x, y / a.y); }

		T&				operator [] (int i)															{ F_ASSERT(i >= 0 && i < 2); return *(&x + i);  }
		const T&		operator [] (int i)													const	{ F_ASSERT(i >= 0 && i < 2); return *(&x + i);  }

		// Friends
		friend TVector2 operator *(const TVector2 &a, const T &b)									{ return TVector2(a.x * b, a.y * b); }
		friend TVector2 operator *(const T &b, const TVector2 &a)									{ return TVector2(a.x * b, a.y * b); }
		friend TVector2 operator /(const TVector2 &a, const T &b)									{ return TVector2(a.x / b, a.y / b); }

		// Operations
		T GetLength()																		const	{ return (T)FSqrt(x * x + y * y); }
		T GetSquaredLength()																const	{ return x * x + y * y; }
		T GetDistanceTo(const TVector2 &Other)												const	{ return (*this - Other).GetLength(); }
		TVector2 UnitProject(const TVector2 &Vector)										const	{ return Vector * Dot(Vector); }
		TVector2 Project(const TVector2 &Vector)											const	{ return Vector * (Dot(Vector) / Vector.GetSquaredLength()); }
		void Reflect(const TVector2 &Normal)														{ *this = *this - 2.0f * Normal * Dot(Normal); }

		template <typename T2>
		TVector2<T2> CastTo() const { return TVector2<T2>(x, y); }

		void Normalize()
		{
			T Length = (T)FSqrt(x * x + y * y);
			F_ASSERT(Length > 0.0f);
			T InverseLength = 1 / Length;

			x *= InverseLength;
			y *= InverseLength;
		}
	};
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	Normalize
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
template <typename T>
F_FORCEINLINE NFramework::TVector2<T> Normalize(const NFramework::TVector2<T> &v)
{
	NFramework::TVector2<T> Copy(v);
	Copy.Normalize();
	return Copy;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	Dot
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
template <typename T>
F_FORCEINLINE T Dot(const NFramework::TVector2<T> &a, const NFramework::TVector2<T> &b)
{
	return a.x*b.x + a.y*b.y;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	Clamp
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
template <typename T>
NFramework::TVector2<T> Clamp(const NFramework::TVector2<T> &v, T Min, T Max)
{
	return NFramework::TVector2<T>(
		Clamp(v.x, Min, Max),
		Clamp(v.y, Min, Max));
}

// Type definitions
typedef NFramework::TVector2<fp32>	vec2;
typedef NFramework::TVector2<fp64>	dvec2;
typedef NFramework::TVector2<int32>	ivec2;
typedef NFramework::TVector2<int8>	bvec2;
typedef NFramework::TVector2<uint8>	ubvec2;

#endif
