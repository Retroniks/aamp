// ----------------------------------------------------------------
// File: vec2.h
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#ifndef FRAMEWORK_MATH_VECTOR2
#define FRAMEWORK_MATH_VECTOR2

#include <framework/base/base.h>
#include <framework/base/libc.h>

namespace NFramework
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

		T&				operator [] (int i)															{ FW_ASSERT(i >= 0 && i < 2); return *(&x + i);  }
		const T&		operator [] (int i)													const	{ FW_ASSERT(i >= 0 && i < 2); return *(&x + i);  }

		// Friends
		friend TVector2 operator *(const TVector2 &a, const T &b)									{ return TVector2(a.x * b, a.y * b); }
		friend TVector2 operator *(const T &b, const TVector2 &a)									{ return TVector2(a.x * b, a.y * b); }
		friend TVector2 operator /(const TVector2 &a, const T &b)									{ return TVector2(a.x / b, a.y / b); }

		// Operations
		T				Dot(const TVector2 &a)												const	{ return x * a.x + y * a.y; }
		T				GetLength()															const	{ return (T)Sqrt(x * x + y * y); }
		T				GetSquaredLength()													const	{ return x * x + y * y; }
		TVector2		UnitProject(const TVector2 &Vector)									const	{ return Vector * Dot(Vector); }
		TVector2		Project(const TVector2 &Vector)										const	{ return Vector * (Dot(Vector) / Vector.GetSquaredLength()); }
		void			Reflect(const TVector2 &Normal)												{ *this = *this - 2.0f * Normal * Dot(Normal); }

		template <typename TO>
		TVector2<TO> CastTo() const { return TVector2<TO>(x, y); }

		const TVector2& Normalize()
		{
			T Length = (T)Sqrt(x * x + y * y);
			FW_ASSERT(Length > 0.0f);
			T InvLength = 1 / Length;

			x *= InvLength;
			y *= InvLength;

			return *this;
		}

		TVector2 GetNormalized() const
		{
			return TVector2<T>(*this).Normalize();
		}
	};

}

// GLSL Compatibility
typedef NFramework::TVector2<fp32>	vec2;
typedef NFramework::TVector2<int32>	ivec2;
typedef NFramework::TVector2<int8>	bvec2;
typedef NFramework::TVector2<uint8>	ubvec2;

#endif
