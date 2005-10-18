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

namespace NMath
{
	bool	ComputeBarycentricCoordinates(const vec2 &p0, const vec2 &p1, const vec2 &p2, const vec2 &p, fp32 &w0, fp32 &w1, fp32 &w2);

	//
	vec3	TriangleNormal(const vec3 &_vertex0, const vec3 &_vertex1, const vec3 &_vertex2);
	vec3	SphericalCoord(fp32 _Radius, fp32 _Phi, fp32 _Theta);
	void	RandomSphereCoords(vec3 &_vector, fp32 _Radius);

	vec2	ClosestPointOnLine(const vec2 &_Point, const vec2 &_LineStartPoint, const vec2 &_LineEndPoint);
	vec3	ClosestPointOnLine(const vec3 &_Point, const vec3 &_LineStartPoint, const vec3 &_LineEndPoint);
	vec3	ClosestPointOnPlane(const vec3 &_Point, const vec3 &_PlaneOrigin, const vec3 &_PlaneNormal);
	bool	PointInFrontOfPlane(const vec3 &_Point, const vec3 &_PlaneOrigin, const vec3 &_PlaneNormal);
	bool	PointOnLine(const vec3 &_Point, const vec3 &_LineStartPoint, const vec3 &_LineEndPoint);
	bool	PointInsideTriangle(const vec2 &p, const vec2 &v0, const vec2 &v1, const vec2 &v2);
	bool	PointInsideTriangle(const vec3 &_Point, const vec3 &_vertex0, const vec3 &_vertex1, const vec3 &_vertex2, const vec3 &_Normal);
	bool	PointInsidePolygon(const vec3 &_Point, int32 _NumVertices, const vec3 _aVertices[], const vec3 &_Normal);

	// Intersection Tests
	bool	PointBoxIntersectionTest(const vec3 &_Point, const vec3 &_boxCenter, float _boxWidth, float _boxHeight, float _boxDepth);
	bool	LinePlaneIntersectionTest(const vec3 &_LineStartPoint, const vec3 &_LineEndPoint, const vec3 &_PlaneOrigin, const vec3 &_PlaneNormal, vec3 &_rIntersecionPoint);
	bool	LinePlaneIntersectionTest(const vec3 &_LineStartPoint, const vec3 &_LineEndPoint, const vec3 &_PlaneOrigin, const vec3 &_PlaneNormal, vec3 &_rIntersecionPoint, fp32 &_rWeight);
	bool	LineTriIntersectionTest(const vec3 &_LineStartPoint, const vec3 &_LineEndPoint, const vec3 &_vertex0, const vec3 &_vertex1, const vec3 &_vertex2, const vec3 &_Normal);
	bool	LineTriIntersectionTest(const vec3 &_LineStartPoint, const vec3 &_LineEndPoint, const vec3 &_LightDirection, const vec3 &_vertex0, const vec3 &_vertex1, const vec3 &_vertex2, const vec3 &_Normal);
	bool	LineTriIntersectionTest(const vec3 &_LineStartPoint, const vec3 &_LineEndPoint, const vec3 &_vertex0, const vec3 &_vertex1, const vec3 &_vertex2, const vec3 &_Normal, vec3 &_rIntersecionPoint);
	bool	LineCubeInsersectionTest(const vec3 &_LineStartPoint, const vec3 &_LineEndPoint, const vec3 &_CubeCenter, float _CubeSize);
	bool	SphereTriEdgesIntersectionTest(const vec3 &_SphereCenter, float _SphereRadius, const vec3 &_vertex0, const vec3 &_vertex1, const vec3 &_vertex2, vec3 &_IntersectionNormal, float &_Distance);
	bool	SphereTriIntersectionTest(const vec3 &_SphereCenter, float _SphereRadius, const vec3 &_vertex0, const vec3 &_vertex1, const vec3 &_vertex2, const vec3 &_Normal, vec3 &_rIntersectionNormal, float &_Distance);
	bool	SphereBoxIntersectionTest(const vec3 &_SphereCenter, float _SphereRadius, const vec3 &_boxCenter, float _boxWidth, float _boxHeight, float _boxDepth);
	bool	SphereCubeIntersectionTest(const vec3 &_SphereCenter, float _SphereRadius, const vec3 &_CubeCenter, float _CubeSize);
	bool	SphereSphereIntersectionTest(const vec3 &_Sphere1Center, float _Sphere1Radius, const vec3 &_Sphere2Center, float _Sphere2Radius);
	bool	BoxFaceIntersectionTest(const vec3 &_boxCenter, float _boxWidth, float _boxHeight, float _boxDepth, const vec3 &_vertex0, const vec3 &_vertex1, const vec3 &_vertex2);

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
		return NFoo::acos(u.Dot(v) / (u.Length() * v.Length()));
	}

	// ----------------------------------------------------------------
	// Name:		GetAngle
	// Description: Return the angle between two 3-Dimensional vectors
	// ----------------------------------------------------------------
	template <typename T>
	inline float GetAngle(const TVector3<T> &u, const TVector3<T> &v)
	{
		return NFoo::acos(u.Dot(v) / (u.Length() * v.Length()));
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
		return Deg * 0.01745329251;
	}

	// ----------------------------------------------------------------
	// Name:		RadToDeg
	// Description: None
	// ----------------------------------------------------------------
	inline fp32 RadToDeg(fp32 Rad)
	{
		return Rad * 57.29577951;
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
