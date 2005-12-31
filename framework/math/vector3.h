// ----------------------------------------------------------------
// File: vector3.h
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#ifndef FRAMEWORK_MATH_VECTOR3
#define FRAMEWORK_MATH_VECTOR3

#include <foo/base/base.h>
#include <foo/base/math.h>

namespace NMath
{

	//
	// 3D Vector
	//
	template <typename T>
	class TVector3
	{
	public:
		T x,y,z;

						TVector3()																	{ x = y = z = 0; }
		explicit		TVector3(T a)																{ x = a; y = a; z = a; }
						TVector3(const TVector3 &_Vector)           								{ x = _Vector.x; y = _Vector.y; z = _Vector.z; }
						TVector3(T a,T b,T c)														{ x = a; y = b; z = c; }

		bool			operator == (const TVector3 &_V)									const	{ return (x == _V.x && y == _V.y && z == _V.z); }
//		bool			operator == (const TVector3 &_V)									const	{ return NFoo::abs(x - _V.x) < 0.1f && NFoo::abs(y - _V.y) < 0.1f && NFoo::abs(z - _V.z) < 0.1f; }
		bool			operator != (const TVector3 &_V)									const	{ return (x != _V.x || y != _V.y || z != _V.z); }
		const TVector3&	operator =  (const TVector3 &_V)											{ x = _V.x; y = _V.y; z = _V.z; return *this; }
		void			operator += (const TVector3 &_V)											{ x += _V.x; y += _V.y; z += _V.z; }
		void			operator -= (const TVector3 &_V)											{ x -= _V.x; y -= _V.y; z -= _V.z; }
		void			operator *= (T _n)															{ x *= _n; y *= _n; z *= _n; }
		void			operator /= (T _n)															{ x /= _n; y /= _n; z /= _n; }

		TVector3		operator - ()														const	{ return TVector3(-x,-y,-z); }
		TVector3		operator + (const TVector3 &_V)										const	{ return TVector3(x + _V.x,y + _V.y,z + _V.z); }
		TVector3		operator - (const TVector3 &_V)										const	{ return TVector3(x - _V.x,y - _V.y,z - _V.z); }

		// Friends
		friend TVector3 operator * (const TVector3 &_V, const T &_N)								{ return TVector3(_V.x * _N,_V.y * _N,_V.z * _N); }
		friend TVector3 operator * (const T &_N, const TVector3 &_V)								{ return TVector3(_V.x * _N,_V.y * _N,_V.z * _N); }
		friend TVector3 operator / (const TVector3 &_V, const T &_N)								{ return TVector3(_V.x / _N,_V.y / _N,_V.z / _N); }

		// Operations
		T				Dot(const TVector3 &_V)												const	{ return x * _V.x + y * _V.y + z * _V.z; }
		T				Length()															const	{ return (T)NFoo::sqrt(x * x + y * y + z * z); }
		T				SquareLength()														const	{ return x * x + y * y + z * z; }
		T				Sum()																const	{ return x + y + z; }
        TVector3		SwapYZ()															const	{ return TVector3(x,z,-y); }
		TVector3		UnitProject(const TVector3 &_Vector)								const	{ return _Vector * Dot(_Vector); }
		TVector3		Project(const TVector3 &_Vector)									const	{ return _Vector * (Dot(_Vector) / _Vector.Length_Squared()); }
		void			ProjectOnPlane(const TVector3 &_Normal)										{ *this = *this - Dot(_Normal) * _Normal; }
		void			Reflect(const TVector3 &_Normal)											{ *this = *this - 2.0f * _Normal * Dot(_Normal); }


		//
		const TVector3& Normalize()
		{
			T InvLength = 1 / (T)NFoo::sqrt(x * x + y * y + z * z);

			x *= InvLength;
			y *= InvLength;
			z *= InvLength;

			return *this;
		}

		//
		TVector3 Normalized() const
		{
			return TVector3<T>(*this).Normalize();
		}

		//
		TVector3 Clamped(T _Lower,T _Higher) const
		{
			return TVector3<T>(Clamp(x,_Lower,_Higher), Clamp(y,_Lower,_Higher), Clamp(z,_Lower,_Higher));
		}
	};

}

// GLSL Compatibility
typedef NMath::TVector3<fp32>	vec3;
typedef NMath::TVector3<int32>	ivec3;
typedef NMath::TVector3<int8>	bvec3;
typedef NMath::TVector3<uint8>	ubvec3;

#endif
