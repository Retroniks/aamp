
// ----------------------------------------------------------------
// File: vector4.h
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#ifndef FRAMEWORK_MATH_VECTOR4
#define FRAMEWORK_MATH_VECTOR4

#include <foo/base/base.h>
#include <foo/base/math.h>
#include "vector3.h"

namespace NMath
{

	//
	// 4D Vector
	//
	template <typename T>
	class TVector4
	{
	public:
		T x,y,z,w;

						TVector4()																	{ x = y = z = w = 0;  }
		explicit		TVector4(const TVector3<T> &_Vector)										{ x = _Vector.x; y = _Vector.y; z = _Vector.z; w = 1; }
						TVector4(const TVector3<T> &_Vector, T _w)									{ x = _Vector.x; y = _Vector.y; z = _Vector.z; w = _w; }
						TVector4(const TVector4 &_Vector)           								{ x = _Vector.x; y = _Vector.y; z = _Vector.z; w = _Vector.w; }
						TVector4(T a)																{ x = a; y = a; z = a; w = a; }
						TVector4(T a,T b,T c)														{ x = a; y = b; z = c; w = 1; }
						TVector4(T a,T b,T c,T d)													{ x = a; y = b; z = c; w = d; }

		bool			operator == (const TVector4 &_V)									const	{ return (x == _V.x && y == _V.y && z == _V.z && w == _V.w); }
		bool			operator != (const TVector4 &_V)									const	{ return (x != _V.x || y != _V.y || z != _V.z || w != _V.w); }
		const TVector4&	operator =  (const TVector4 &_V)											{ x = _V.x; y = _V.y; z = _V.z; w = _V.w; return *this; }
		void			operator += (const TVector4 &_V)											{ x += _V.x; y += _V.y; z += _V.z; w += _V.w; }
		void			operator -= (const TVector4 &_V)											{ x -= _V.x; y -= _V.y; z -= _V.z; w -= _V.w; }
		void			operator *= (T _n)															{ x *= _n; y *= _n; z *= _n; w *= _n; }
		void			operator /= (T _n)															{ x /= _n; y /= _n; z /= _n; w /= _n; }

		TVector4		operator - ()														const	{ return TVector4(-x,-y,-z,-w); }
		TVector4		operator + (const TVector4 &_V)										const	{ return TVector4(x + _V.x,y + _V.y,z + _V.z,w + _V.w); }
		TVector4		operator - (const TVector4 &_V)										const	{ return TVector4(x - _V.x,y - _V.y,z - _V.z,w - _V.w); }

		// Friends
		friend TVector4 operator * (const TVector4 &_V,const T &_N)									{ return TVector4(_V.x * _N,_V.y * _N,_V.z * _N,_V.w * _N); }
		friend TVector4 operator * (const T &_N,const TVector4 &_V)									{ return TVector4(_V.x * _N,_V.y * _N,_V.z * _N,_V.w * _N); }
		friend TVector4 operator / (const TVector4 &_V,const T &_N)									{ return TVector4(_V.x / _N,_V.y / _N,_V.z / _N,_V.w / _N); }

		// Operations
		T				Dot(const TVector3<T> &_V)											const	{ return x * _V.x + y * _V.y + z * _V.z; }
		T				Dot(const TVector4<T> &_V)											const	{ return x * _V.x + y * _V.y + z * _V.z + w * _V.w; }
		T				Length()															const	{ return (T)NFoo::sqrt(x * x + y * y + z * z + w * w); }
		T				SquareLength()														const	{ return x * x + y * y + z * z + w * w; }
		TVector4		UnitProject(const TVector4 &_Vector)								const	{ return _Vector * DotProduct(_Vector); }
		TVector4		Project(const TVector4 &_Vector)									const	{ return _Vector * (DotProduct(_Vector) / _Vector.Length_Squared()); }

		TVector3<T>		ToVector3()															const	{ return TVector3<T>(x,y,z); }

		//
		const TVector4& Normalize()
		{
			T InvLength = 1 / (T)NFoo::sqrt(x * x + y * y + z * z + w * w);

			x *= InvLength;
			y *= InvLength;
			z *= InvLength;
			w *= InvLength;

			return *this;
		}

		//
		const TVector4& NormalizeVec3()
		{
			T InvLength = 1 / (T)NFoo::sqrt(x * x + y * y + z * z);

			x *= InvLength;
			y *= InvLength;
			z *= InvLength;

			return *this;
		}

		//
		TVector4 Normalized() const
		{
			return TVector4<T>(*this).Normalize();
		}

		//
		const TVector4& HomogenousNormalize()
		{
			Assert(w != 0);
			T InvW = 1 / w;
			x *= InvW;
			y *= InvW;
			z *= InvW;
			w = 1;

			return *this;
		}

		//
		TVector4 HomogenousNormalized() const
		{
			return TVector4<T>(*this).HomogenousNormalize();
		}
	};

}

// GLSL Compatibility
typedef NMath::TVector4<fp32>	vec4;
typedef NMath::TVector4<int32>	ivec4;

#endif
