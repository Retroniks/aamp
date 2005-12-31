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
						TVector2(const TVector2<T> &_Vector)										{ x = _Vector.x; y = _Vector.y; }
						TVector2(T a,T b)															{ x = a; y = b; }

		bool			operator ==(const TVector2 &_V)										const	{ return (x == _V.x && y == _V.y); }
		bool			operator !=(const TVector2 &_V)										const	{ return (x != _V.x || y != _V.y); }
		const TVector2& operator =	(const TVector2 &_V)											{ x = _V.x; y = _V.y; return *this; }
		void			operator +=(const TVector2 &_V)												{ x += _V.x; y += _V.y; }
		void			operator -=(const TVector2 &_V)												{ x -= _V.x; y -= _V.y; }
		void			operator *=(T _n)															{ x *= _n; y *= _n; }
		void			operator /=(T _n)															{ x /= _n; y /= _n; }

		TVector2		operator -()														const	{ return TVector2(-x,-y); }
		TVector2		operator +(const TVector2 &_V)										const	{ return TVector2(x + _V.x,y + _V.y); }
		TVector2		operator -(const TVector2 &_V)										const	{ return TVector2(x - _V.x,y - _V.y); }

		// Friends
		friend TVector2 operator *(const TVector2 &_V,const T &_N)									{ return TVector2(_V.x * _N,_V.y * _N); }
		friend TVector2 operator *(const T &_N,const TVector2 &_V)									{ return TVector2(_V.x * _N,_V.y * _N); }
		friend TVector2 operator /(const TVector2 &_V,const T &_N)									{ return TVector2(_V.x / _N,_V.y / _N); }

		// Operations
		T				Dot(const TVector2 &_V)												const	{ return x * _V.x + y * _V.y; }
		T				Length()															const	{ return (T)NFoo::sqrt(x * x + y * y); }
		T				SquareLength()														const	{ return x * x + y * y; }
		TVector2		UnitProject(const TVector2 &_Vector)								const	{ return _Vector * DotProduct(_Vector); }
		TVector2		Project(const TVector2 &_Vector)									const	{ return _Vector * (DotProduct(_Vector) / _Vector.Length_Squared()); }
		void			Reflect(const TVector2 &_Normal)											{ *this = *this - 2.0f * _Normal * DotProduct(_Normal); }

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
		TVector2 Clamped(T _Lower,T _Higher) const
		{
			return TVector2<T>(Clamp(x,_Lower,_Higher), Clamp(y,_Lower,_Higher));
		}
	};

}

// GLSL Compatibility
typedef NMath::TVector2<fp32>	vec2;
typedef NMath::TVector2<int32>	ivec2;
typedef NMath::TVector2<int8>	bvec2;
typedef NMath::TVector2<uint8>	ubvec2;

#endif
