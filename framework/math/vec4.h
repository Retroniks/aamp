// ----------------------------------------------------------------
// File: vec4.h
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#ifndef FRAMEWORK_MATH_VECTOR4
#define FRAMEWORK_MATH_VECTOR4

#include <framework/base/base.h>
#include <framework/base/libc.h>
#include "vec3.h"

namespace NFramework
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
		explicit		TVector4(T* p)																{ x = *p++; y = *p++; z = *p++; w = *p; }
						TVector4(const TVector3<T> &v, T a = 1)										{ x = v.x; y = v.y; z = v.z; w = a; }
						TVector4(const TVector4 &v)				 									{ x = v.x; y = v.y; z = v.z; w = v.w; }
						TVector4(T a)																{ x = a; y = a; z = a; w = a; }
						TVector4(T a, T b, T c)														{ x = a; y = b; z = c; w = 1; }
						TVector4(T a, T b, T c, T d)												{ x = a; y = b; z = c; w = d; }

		bool			operator == (const TVector4 &a)										const	{ return (x == a.x && y == a.y && z == a.z && w == a.w); }
		bool			operator != (const TVector4 &a)										const	{ return (x != a.x || y != a.y || z != a.z || w != a.w); }
		const TVector4&	operator =  (const TVector4 &a)												{ x = a.x; y = a.y; z = a.z; w = a.w; return *this; }
		void			operator += (const TVector4 &a)												{ x += a.x; y += a.y; z += a.z; w += a.w; }
		void			operator -= (const TVector4 &a)												{ x -= a.x; y -= a.y; z -= a.z; w -= a.w; }
		void			operator *= (T v)															{ x *= v; y *= v; z *= v; w *= v; }
		void			operator /= (T v)															{ x /= v; y /= v; z /= v; w /= v; }

		TVector4		operator - ()														const	{ return TVector4(-x, -y, -z, -w); }
		TVector4		operator + (const TVector4 &a)										const	{ return TVector4(x + a.x, y + a.y, z + a.z, w + a.w); }
		TVector4		operator - (const TVector4 &a)										const	{ return TVector4(x - a.x, y - a.y, z - a.z, w - a.w); }
		TVector4		operator * (const TVector4 &a)										const	{ return TVector4(x * a.x, y - a.y, z * a.z, w * a.w); }
		TVector4		operator / (const TVector4 &a)										const	{ return TVector4(x / a.x, y / a.y, z / a.z, w / a.w); }

		T&				operator [] (int i)															{ FW_ASSERT(i >= 0 && i < 4); return *(&x + i);  }
		const T&		operator [] (int i)													const	{ FW_ASSERT(i >= 0 && i < 4); return *(&x + i);  }

		// Friends
		friend TVector4 operator * (const TVector4 &a, const T &b)									{ return TVector4(a.x * b, a.y * b, a.z * b, a.w * b); }
		friend TVector4 operator * (const T &b, const TVector4 &a)									{ return TVector4(a.x * b, a.y * b, a.z * b, a.w * b); }
		friend TVector4 operator / (const TVector4 &a, const T &b)									{ return TVector4(a.x / b, a.y / b, a.z / b, a.w / b); }

		// Operations
		T				Dot(const TVector4<T> &a)											const	{ return x * a.x + y * a.y + z * a.z + w * a.w; }
		T				GetLength()															const	{ return (T)Sqrt(x * x + y * y + z * z + w * w); }
		T				GetSquareLength()													const	{ return x * x + y * y + z * z + w * w; }
		TVector3<T>		GetVec3()															const	{ return TVector3<T>(x, y, z); }

		const TVector4& Normalize()
		{
			T Length = (T)Sqrt(x * x + y * y + z * z + w * w);
			FW_ASSERT(Length > 0.0f);
			T InvLength = 1 / Length;

			x *= InvLength;
			y *= InvLength;
			z *= InvLength;
			w *= InvLength;

			return *this;
		}

		const TVector4& NormalizeVec3()
		{
			T Length = (T)Sqrt(x * x + y * y + z * z);
			FW_ASSERT(Length > 0.0f);
			T InvLength = 1 / Length;

			x *= InvLength;
			y *= InvLength;
			z *= InvLength;

			return *this;
		}

		TVector4 GetNormalized() const
		{
			return TVector4<T>(*this).Normalize();
		}

		const TVector4& HomogenousNormalize()
		{
			FW_ASSERT(w != 0);
			T InvW = 1 / w;
			x *= InvW;
			y *= InvW;
			z *= InvW;
			w = 1;

			return *this;
		}

		TVector4 GetHomogenousNormalized() const
		{
			return TVector4<T>(*this).HomogenousNormalize();
		}
	};

}

// GLSL Compatibility
typedef NFramework::TVector4<fp32>	vec4;
typedef NFramework::TVector4<int32>	ivec4;
typedef NFramework::TVector4<int8>	bvec4;
typedef NFramework::TVector4<uint8>	ubvec4;

#endif
