// ----------------------------------------------------------------
// File: vec3.h
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#ifndef FRAMEWORK_MATH_VECTOR3
#define FRAMEWORK_MATH_VECTOR3

#include <framework/base/base.h>
#include <framework/base/libc.h>

namespace NFramework
{

	//
	// 3D Vector
	//
	template <typename T>
	class TVector3
	{
	public:
						TVector3()																	{ x = y = z = 0; }
		explicit		TVector3(T a)																{ x = a; y = a; z = a; }
		explicit		TVector3(T* p)																{ x = *p++; y = *p++; z = *p; }
						TVector3(const TVector3 &a)           										{ x = a.x; y = a.y; z = a.z; }
						TVector3(T a, T b, T c)														{ x = a; y = b; z = c; }

		bool			operator == (const TVector3 &a)										const	{ return (x == a.x && y == a.y && z == a.z); }
		bool			operator != (const TVector3 &a)										const	{ return (x != a.x || y != a.y || z != a.z); }
		const TVector3&	operator =  (const TVector3 &a)												{ x = a.x; y = a.y; z = a.z; return *this; }
		void			operator += (const TVector3 &a)												{ x += a.x; y += a.y; z += a.z; }
		void			operator -= (const TVector3 &a)												{ x -= a.x; y -= a.y; z -= a.z; }
		void			operator *= (T v)															{ x *= v; y *= v; z *= v; }
		void			operator /= (T v)															{ x /= v; y /= v; z /= v; }

		TVector3		operator - ()														const	{ return TVector3(-x, -y, -z); }
		TVector3		operator + (const TVector3 &a)										const	{ return TVector3(x + a.x, y + a.y, z + a.z); }
		TVector3		operator - (const TVector3 &a)										const	{ return TVector3(x - a.x, y - a.y, z - a.z); }
		TVector3		operator * (const TVector3 &a)										const	{ return TVector3(x * a.x, y - a.y, z * a.z); }
		TVector3		operator / (const TVector3 &a)										const	{ return TVector3(x / a.x, y / a.y, z / a.z); }

		T&				operator [] (int i)															{ FW_ASSERT(i >= 0 && i < 3); return *(&x + i);  }
		const T&		operator [] (int i)													const	{ FW_ASSERT(i >= 0 && i < 3); return *(&x + i);  }

		// Friends
		friend TVector3 operator * (const TVector3 &a, const T &b)									{ return TVector3(a.x * b, a.y * b, a.z * b); }
		friend TVector3 operator * (const T &b, const TVector3 &a)									{ return TVector3(a.x * b, a.y * b, a.z * b); }
		friend TVector3 operator / (const TVector3 &a, const T &b)									{ return TVector3(a.x / b, a.y / b, a.z / b); }

		// Operations
		T				Dot(const TVector3 &a)												const	{ return x * a.x + y * a.y + z * a.z; }
		TVector3		Cross(const TVector3 &v)											const	{ return TVector3(y*v.z - z*v.y, z*v.x - x*v.z, x*v.y - y*v.x); }
		T				GetLength()															const	{ return (T)Sqrt(x * x + y * y + z * z); }
		T				GetSquareLength()													const	{ return x * x + y * y + z * z; }
		T				Sum()																const	{ return x + y + z; }
		TVector3		UnitProject(const TVector3 &Vector)									const	{ return Vector * Dot(Vector); }
		TVector3		Project(const TVector3 &Vector)										const	{ return Vector * Dot(Vector) / Vector.GetSquaredLength(); }
		void			ProjectOnPlane(const TVector3 &Normal)										{ *this = *this - Dot(Normal) * Normal; }
		void			Reflect(const TVector3 &Normal)												{ *this = *this - 2.0f * Normal * Dot(Normal); }
		T				GetDistanceTo(const TVector3 &Other)								const	{ return (*this - Other).GetLength(); }
		T				GetSquareDistanceTo(const TVector3 &Other)							const	{ return (*this - Other).GetSquareLength(); }

		const TVector3& Normalize()
		{
			T Length = (T)Sqrt(x * x + y * y + z * z);
			FW_ASSERT(Length > 0.0f);
			T InvLength = 1 / Length;

			x *= InvLength;
			y *= InvLength;
			z *= InvLength;

			return *this;
		}

		TVector3 GetNormalized() const
		{
			return TVector3(*this).Normalize();
		}

		TVector3 GetClamped(T a, T b) const
		{
			return TVector3(Clamp(x, a, b), Clamp(y, a, b), Clamp(z, a, b));
		}

	public:
		T x,y,z;
	};

}

// GLSL Compatibility
typedef NFramework::TVector3<fp32>	vec3;
typedef NFramework::TVector3<fp64>	dvec3;
typedef NFramework::TVector3<int32>	ivec3;
typedef NFramework::TVector3<int8>	bvec3;
typedef NFramework::TVector3<uint8>	ubvec3;

#endif
