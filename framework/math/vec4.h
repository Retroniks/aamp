// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// File: vec4.h
//
// Copyright (C) Markus Buretorp
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

#ifndef FRAMEWORK_MATH_VEC4
#define FRAMEWORK_MATH_VEC4

#include <framework/base/base.h>
#include <framework/base/libc.h>
#include "vec3.h"

namespace NFramework
{
	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	// Class:		TVector4
	// Description: N/A
	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	template <typename T>
	class TVector4
	{
	public:
							TVector4()																	{ x = y = z = w = 0;  }
		explicit			TVector4(T* p)																{ x = *p++; y = *p++; z = *p++; w = *p; }
							TVector4(const TVector3<T> &v, T a = 1)										{ x = v.x; y = v.y; z = v.z; w = a; }
							TVector4(const TVector4 &v)				 									{ x = v.x; y = v.y; z = v.z; w = v.w; }
							TVector4(T a)																{ x = a; y = a; z = a; w = a; }
							TVector4(T a, T b, T c)														{ x = a; y = b; z = c; w = 1; }
							TVector4(T a, T b, T c, T d)												{ x = a; y = b; z = c; w = d; }
		template <class T2> TVector4(const TVector3<T2> &a)												{ x = (T)a.x; y = (T)a.y; z = (T)a.z; w = (T)a.w; }

		bool				operator == (const TVector4 &a)										const	{ return (x == a.x && y == a.y && z == a.z && w == a.w); }
		bool				operator != (const TVector4 &a)										const	{ return (x != a.x || y != a.y || z != a.z || w != a.w); }
		const TVector4&		operator =  (const TVector4 &a)												{ x = a.x; y = a.y; z = a.z; w = a.w; return *this; }
		void				operator += (const TVector4 &a)												{ x += a.x; y += a.y; z += a.z; w += a.w; }
		void				operator -= (const TVector4 &a)												{ x -= a.x; y -= a.y; z -= a.z; w -= a.w; }
		void				operator *= (T v)															{ x *= v; y *= v; z *= v; w *= v; }
		void				operator /= (T v)															{ x /= v; y /= v; z /= v; w /= v; }

		TVector4			operator - ()														const	{ return TVector4(-x, -y, -z, -w); }
		TVector4			operator + (const TVector4 &a)										const	{ return TVector4(x + a.x, y + a.y, z + a.z, w + a.w); }
		TVector4			operator - (const TVector4 &a)										const	{ return TVector4(x - a.x, y - a.y, z - a.z, w - a.w); }
		TVector4			operator * (const TVector4 &a)										const	{ return TVector4(x * a.x, y - a.y, z * a.z, w * a.w); }
		TVector4			operator / (const TVector4 &a)										const	{ return TVector4(x / a.x, y / a.y, z / a.z, w / a.w); }

		T&					operator [] (int i)															{ F_ASSERT(i >= 0 && i < 4); return *(&x + i);  }
		const T&			operator [] (int i)													const	{ F_ASSERT(i >= 0 && i < 4); return *(&x + i);  }

		friend TVector4 	operator * (const TVector4 &a, const T &b)									{ return TVector4(a.x * b, a.y * b, a.z * b, a.w * b); }
		friend TVector4 	operator * (const T &b, const TVector4 &a)									{ return TVector4(a.x * b, a.y * b, a.z * b, a.w * b); }
		friend TVector4 	operator / (const TVector4 &a, const T &b)									{ return TVector4(a.x / b, a.y / b, a.z / b, a.w / b); }

		TVector3<T>			GetVec3()															const	{ return TVector3<T>(x, y, z); }
		T					GetLength()															const	{ return (T)Sqrt(x * x + y * y + z * z + w * w); }
		T					GetSquareLength()													const	{ return x * x + y * y + z * z + w * w; }
		void				Normalize();
		void				HomogenousNormalize();

	public:
		T x,y,z,w;
	};

	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	// Function:	Normalize
	// Description: N/A
	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	template <typename T>
	void NFramework::TVector4<T>::Normalize()
	{
		T Length = (T)Sqrt(x * x + y * y + z * z);
		F_ASSERT(Length > 0);

		T InverseLength = 1 / Length;
		x *= InverseLength;
		y *= InverseLength;
		z *= InverseLength;
	}

	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	// Function:	HomogenousNormalize
	// Description: N/A
	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	template <typename T>
	void NFramework::TVector4<T>::HomogenousNormalize()
	{
		F_ASSERT(w != 0);

		T InverseW = 1 / w;
		x *= InverseW;
		y *= InverseW;
		z *= InverseW;
		w = 1;
	}
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	Normalize
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
template <typename T>
F_FORCEINLINE NFramework::TVector4<T> Normalize(const NFramework::TVector4<T> &v)
{
	NFramework::TVector4<T> Copy(v);
	Copy.Normalize();
	return Copy;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	Dot
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
template <typename T>
F_FORCEINLINE T Dot(const NFramework::TVector4<T> &a, const NFramework::TVector4<T> &b)
{
	return a.x*b.x + a.y*b.y + a.z*b.z + a.w*b.w;
}

// Type definitions
typedef NFramework::TVector4<fp32>	vec4;
typedef NFramework::TVector4<fp64>	dvec4;
typedef NFramework::TVector4<int32>	ivec4;
typedef NFramework::TVector4<int8>	bvec4;
typedef NFramework::TVector4<uint8>	ubvec4;

#endif
