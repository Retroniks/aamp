// ----------------------------------------------------------------
// File: math.h
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#ifndef FRAMEWORK_MATH
#define FRAMEWORK_MATH

#include <foo/base/base.h>
#include <foo/base/math.h>
#include "vector2.h"
#include "vector3.h"

namespace NFramework
{
	vec3	ComputeFaceNormal(const vec3 &v0, const vec3 &v1, const vec3 &v2);
	bool	ComputeBarycentricCoordinates(const vec2 &p0, const vec2 &p1, const vec2 &p2, const vec2 &p, fp32 &w0, fp32 &w1, fp32 &w2, fp32 eps = 0);
	vec3	ComputeSphericalCoordinate(fp32 Radius, fp32 Phi, fp32 Theta);

	vec2	ClosestPointOnLine(const vec2 &Point, const vec2 &LineStartPoint, const vec2 &LineEndPoint);
	vec3	ClosestPointOnLine(const vec3 &Point, const vec3 &LineStartPoint, const vec3 &LineEndPoint);
	vec3	ClosestPointOnPlane(const vec3 &Point, const vec3 &PlaneOrigin, const vec3 &PlaneNormal);
	bool	PointInsideTriangle(const vec2 &p, const vec2 &v0, const vec2 &v1, const vec2 &v2, fp32 Epsilon);
	bool	PointInsideTriangle(const vec3 &p, const vec3 &v0, const vec3 &v1, const vec3 &v2, const vec3 &n, fp32 Epsilon);

	bool	LineSegmentIntersectionTest(const vec2 &s0, const vec2 &e0, const vec2 &s1, const vec2 &e1);

	// ----------------------------------------------------------------
	// Name:		CrossProduct
	// Description: None
	// ----------------------------------------------------------------
	template <typename T>
	inline TVector3<T> CrossProduct(const TVector3<T> &v1, const TVector3<T> &v2)
	{
		return TVector3<T>(v1.y * v2.z - v1.z * v2.y, v1.z * v2.x - v1.x * v2.z, v1.x * v2.y - v1.y * v2.x);
	}

	// ----------------------------------------------------------------
	// Name:		GetAngle
	// Description: Return the angle between two 2-Dimensional vectors
	// ----------------------------------------------------------------
	template <typename T>
	inline float GetAngle(const TVector2<T> &u, const TVector2<T> &v)
	{
		return NFoo::acos(u.Dot(v) / (u.GetLength() * v.GetLength()));
	}

	// ----------------------------------------------------------------
	// Name:		GetAngle
	// Description: Return the angle between two 3-Dimensional vectors
	// ----------------------------------------------------------------
	template <typename T>
	inline float GetAngle(const TVector3<T> &u, const TVector3<T> &v)
	{
		return NFoo::acos(u.Dot(v) / (u.GetLength() * v.GetLength()));
	}

	// ----------------------------------------------------------------
	// Name:		Abs
	// Description: Return the absolute of a scalar
	// ----------------------------------------------------------------
	template <typename T>
	inline T Abs(const T &Scalar)
	{
		return Scalar < 0 ? -Scalar : Scalar;
	}

	// ----------------------------------------------------------------
	// Name:		Sign
	// Description: Return the sign of a scalar
	// ----------------------------------------------------------------
	template <typename T>
	inline int Sign(const T &Scalar)
	{
		return Scalar < 0 ? -1 : 1;
	}

	// ----------------------------------------------------------------
	// Name:		DegToRad
	// Description: None
	// ----------------------------------------------------------------
	inline fp32 DegToRad(fp32 Deg)
	{
		return Deg * 0.01745329251f;
	}

	// ----------------------------------------------------------------
	// Name:		RadToDeg
	// Description: None
	// ----------------------------------------------------------------
	inline fp32 RadToDeg(fp32 Rad)
	{
		return Rad * 57.29577951f;
	}

	// ----------------------------------------------------------------
	// Name:		Lerp
	// Description: Linear Interpolation
	// ----------------------------------------------------------------
	template <typename T>
	inline T Lerp(const T &a, const T &b, fp32 t)
	{
		return T(a + t * (b - a));
	}

	/*
	// ----------------------------------------------------------------
	// Name:		Slerp
	// Description: Spherical Interpolation
	// ----------------------------------------------------------------
	template <typename T>
	inline T Slerp(const T &_a, const T &_b, fp32 _t)
	{
		fp32 Alpha = GetAngle(_a,_b) * 0.5f;
		return  (_a * NFoo::sin((1.0f - _t) * Alpha) + _b * NFoo::sin(_t * Alpha)) / NFoo::sin(Alpha);
	}

	// ----------------------------------------------------------------
	// Name:		UnitSlerp
	// Description: Spherical Interpolation
	// ----------------------------------------------------------------
	template <typename T>
	inline T UnitSlerp(const T &_a, const T &_b, fp32 _t)
	{
		fp32 Alpha = GetUnitLengthAngle(_a,_b) * 0.5f;
		return  (_a * NFoo::sin((1.0f - _t) * Alpha) + _b * NFoo::sin(_t * Alpha)) / NFoo::sin(Alpha);
	}
	*/

	//
	// TBinrayNumber
	//
	template <int N, int I = 0>
	class TBinaryNumber
	{
	public:
		enum { EValue = N % 2 * (1 << I) + TBinaryNumber<N / 10, I + 1>::EValue };
	};

	template <int N>
	class TBinaryNumber<0, N>
	{
	public:
		enum { EValue = 0 };
	};

}

#endif
