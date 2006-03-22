// ----------------------------------------------------------------
// File: vector2.h
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#ifndef FRAMEWORK_MATH_VECTOR2
#define FRAMEWORK_MATH_VECTOR2

#include <foo/base/base.h>
#include <foo/base/math.h>

namespace NMath
{

	//
	// 2D Vector
	//
	template <typename T>
	class TVector2
	{
	public:
		T x,y;

						TVector2()																	{ x = y = 0; }
		explicit		TVector2(T a)																{ x = a; y = a; }
						TVector2(const TVector2<T> &a)												{ x = a.x; y = a.y; }
						TVector2(T a,T b)															{ x = a; y = b; }

		bool			operator ==(const TVector2 &a)										const	{ return (x == a.x && y == a.y); }
		bool			operator !=(const TVector2 &a)										const	{ return (x != a.x || y != a.y); }
		const TVector2& operator =	(const TVector2 &a)												{ x = a.x; y = a.y; return *this; }
		void			operator +=(const TVector2 &a)												{ x += a.x; y += a.y; }
		void			operator -=(const TVector2 &a)												{ x -= a.x; y -= a.y; }
		void			operator *=(T a)															{ x *= _n; y *= _n; }
		void			operator /=(T a)															{ x /= _n; y /= _n; }

		TVector2		operator -()														const	{ return TVector2(-x, -y); }
		TVector2		operator +(const TVector2 &a)										const	{ return TVector2(x + a.x, y + a.y); }
		TVector2		operator -(const TVector2 &a)										const	{ return TVector2(x - a.x, y - a.y); }

		// Friends
		friend TVector2 operator *(const TVector2 &a, const T &b)									{ return TVector2(a.x * b, a.y * b); }
		friend TVector2 operator *(const T &b, const TVector2 &a)									{ return TVector2(a.x * b, a.y * b); }
		friend TVector2 operator /(const TVector2 &a, const T &b)									{ return TVector2(a.x / b, a.y / b); }

		// Operations
		T				Dot(const TVector2 &a)												const	{ return x * a.x + y * a.y; }
		T				GetLength()															const	{ return (T)NFoo::sqrt(x * x + y * y); }
		T				GetSquaredLength()													const	{ return x * x + y * y; }
		TVector2		UnitProject(const TVector2 &Vector)									const	{ return Vector * DotProduct(Vector); }
		TVector2		Project(const TVector2 &Vector)										const	{ return Vector * (DotProduct(Vector) / Vector.GetSquaredLength()); }
		void			Reflect(const TVector2 &Normal)												{ *this = *this - 2.0f * Normal * DotProduct(Normal); }

		//
		const TVector2& Normalize()
		{
			T InvLength = 1 / (T)NFoo::sqrt(x * x + y * y);

			x *= InvLength;
			y *= InvLength;

			return *this;
		}

		//
		TVector2 Normalized() const
		{
			return TVector2<T>(*this).Normalize();
		}

		//	
		TVector2 Clamped(T a, T b) const
		{
			return TVector2<T>(Clamp(x, a, b), Clamp(y, a, b));
		}
	};

}

// GLSL Compatibility
typedef NMath::TVector2<fp32>	vec2;
typedef NMath::TVector2<int32>	ivec2;
typedef NMath::TVector2<int8>	bvec2;
typedef NMath::TVector2<uint8>	ubvec2;

#endif
