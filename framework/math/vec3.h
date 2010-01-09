// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// File: vec3.h
//
// Copyright (C) Markus Buretorp
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

#ifndef FRAMEWORK_MATH_VEC3
#define FRAMEWORK_MATH_VEC3

#include <framework/base/base.h>
#include <framework/base/libc.h>

namespace NFramework
{
	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	// Class:		TVector3
	// Description: N/A
	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	template <typename T>
	class TVector3
	{
	public:
							TVector3()																	{ x = y = z = 0; }
		explicit			TVector3(T a)																{ x = a; y = a; z = a; }
		explicit			TVector3(T* p)																{ x = *p++; y = *p++; z = *p; }
							TVector3(T a, T b, T c)														{ x = a; y = b; z = c; }
		template <class T2> TVector3(const TVector3<T2> &a)											{ x = (T)a.x; y = (T)a.y; z = (T)a.z; }

		bool				operator == (const TVector3 &a)										const	{ return (x == a.x && y == a.y && z == a.z); }
		bool				operator != (const TVector3 &a)										const	{ return (x != a.x || y != a.y || z != a.z); }
		const TVector3&		operator =  (const TVector3 &a)												{ x = a.x; y = a.y; z = a.z; return *this; }
		void				operator += (const TVector3 &a)												{ x += a.x; y += a.y; z += a.z; }
		void				operator -= (const TVector3 &a)												{ x -= a.x; y -= a.y; z -= a.z; }
		void				operator *= (T v)															{ x *= v; y *= v; z *= v; }
		void				operator /= (T v)															{ x /= v; y /= v; z /= v; }

		TVector3			operator - ()														const	{ return TVector3(-x, -y, -z); }
		TVector3			operator + (const TVector3 &a)										const	{ return TVector3(x + a.x, y + a.y, z + a.z); }
		TVector3			operator - (const TVector3 &a)										const	{ return TVector3(x - a.x, y - a.y, z - a.z); }
		TVector3			operator * (const TVector3 &a)										const	{ return TVector3(x * a.x, y - a.y, z * a.z); }
		TVector3			operator / (const TVector3 &a)										const	{ return TVector3(x / a.x, y / a.y, z / a.z); }

		T&					operator [] (int i)															{ F_ASSERT(i >= 0 && i < 3); return *(&x + i);  }
		const T&			operator [] (int i)													const	{ F_ASSERT(i >= 0 && i < 3); return *(&x + i);  }

		friend TVector3 	operator * (const TVector3 &a, const T &b)									{ return TVector3(a.x * b, a.y * b, a.z * b); }
		friend TVector3 	operator * (const T &b, const TVector3 &a)									{ return TVector3(a.x * b, a.y * b, a.z * b); }
		friend TVector3 	operator / (const TVector3 &a, const T &b)									{ return TVector3(a.x / b, a.y / b, a.z / b); }

		//friend CInputStream& operator << (CInputStream &s, TVector3 &v) { s >> v.x >> v.y >> v.z; return s; }
		//friend COutputStream& operator << (COutputStream &s, const TVector3 &v) { s << v.x << v.y << v.z; return s; }

		T 					GetLength()															const	{ return (T)Sqrt(x * x + y * y + z * z); }
		T 					GetSquareLength()													const	{ return x * x + y * y + z * z; }
		T 					GetDistanceTo(const TVector3 &Other)								const	{ return (*this - Other).GetLength(); }
		T 					GetSquareDistanceTo(const TVector3 &Other)							const	{ return (*this - Other).GetSquareLength(); }
		void				Normalize();
		void				NormalizeSafe();

	public:
		T x,y,z;
	};

	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	// Function:	Normalize
	// Description: N/A
	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	template <typename T>
	void NFramework::TVector3<T>::Normalize()
	{
		T Length = (T)Sqrt(x * x + y * y + z * z);
		F_ASSERT(Length > 0);

		T InverseLength = 1 / Length;
		x *= InverseLength;
		y *= InverseLength;
		z *= InverseLength;
	}

	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	// Function:	NormalizeSafe
	// Description: N/A
	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	template <typename T>
	void NFramework::TVector3<T>::NormalizeSafe()
	{
		T Length = (T)Sqrt(x * x + y * y + z * z);

		if (Length > 1e-8f)
		{
			T InverseLength = 1 / Length;
			x *= InverseLength;
			y *= InverseLength;
			z *= InverseLength;
		}
	}
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	Normalize
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
template <typename T>
F_FORCEINLINE NFramework::TVector3<T> Normalize(const NFramework::TVector3<T> &v)
{
	NFramework::TVector3<T> Copy(v);
	Copy.Normalize();
	return Copy;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	NormalizeSafe
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
template <typename T>
F_FORCEINLINE NFramework::TVector3<T> NormalizeSafe(const NFramework::TVector3<T> &v)
{
	NFramework::TVector3<T> Copy(v);
	Copy.NormalizeSafe();
	return Copy;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	Dot
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
template <typename T>
F_FORCEINLINE T Dot(const NFramework::TVector3<T> &a, const NFramework::TVector3<T> &b)
{
	return a.x*b.x + a.y*b.y + a.z*b.z;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	Cross
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
template <typename T>
F_FORCEINLINE NFramework::TVector3<T> Cross(const NFramework::TVector3<T> &a, const NFramework::TVector3<T> &b)
{
	return NFramework::TVector3<T>(a.y*b.z - a.z*b.y, a.z*b.x - a.x*b.z, a.x*b.y - a.y*b.x);
}

//	template <typename T>
//	TVector3<T> ProjectVector(const TVector3<T> &a, const TVector3<T> &b)
//	{
//		T k = Dot(a, b) / b.GetSquareLength();
//		return b * k;
//	}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	ProjectVector
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
template <typename T>
NFramework::TVector3<T> ProjectVector(const NFramework::TVector3<T> &a, const NFramework::TVector3<T> &b)
{
	F_ASSERT2(Abs(b.GetSquareLength() - 1) < 0.001f, "Vector not normalized");  
	return a * Dot(a, b);
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	ProjectPlane
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
template <typename T>
void ProjectPlane(const NFramework::TVector3<T> &v, const NFramework::TVector3<T> &n)
{
	return v - n * Dot(v, n);
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	Reflect
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
template <typename T>
void Reflect(const NFramework::TVector3<T> &v, const NFramework::TVector3<T> &n)
{
	return v - 2.0f * n * Dot(v, n);
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	Clamp
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
template <typename T0, typename T1, typename T2>
NFramework::TVector3<T0> Clamp(const NFramework::TVector3<T0> &v, T1 Min, T2 Max)
{
	return NFramework::TVector3<T0>(
		Clamp(v.x, Min, Max),
		Clamp(v.y, Min, Max),
		Clamp(v.z, Min, Max));
}

// Type definitions
typedef NFramework::TVector3<fp32>	vec3;
typedef NFramework::TVector3<fp64>	dvec3;
typedef NFramework::TVector3<int32>	ivec3;
typedef NFramework::TVector3<int8>	bvec3;
typedef NFramework::TVector3<uint8>	ubvec3;

#endif
