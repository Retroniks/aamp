// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// File: mathutil.h
//
// Copyright (C) Markus Buretorp
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

#pragma once

#include <framework/base/base.h>
#include <framework/base/libc.h>
#include "vec2.h"
#include "vec3.h"
#include "mat4.h"

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	FMathUtil
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
class FMathUtil
{
public:
	// Look-at matrix
	static mat4 LookAt(const vec3& View, const vec3& Up);
	// Look-at matrix
	static mat4 LookAt(const vec3& Position, const vec3& View, const vec3& Up);
	// Orthographic proejction matrix
	static mat4 ProjectionOrtho(fp32 xmin, fp32 xmax, fp32 ymin, fp32 ymax, fp32 zmin, fp32 zmax);
	// Perspective projection matrix
	static mat4 ProjectionPerspective(fp32 Fov, fp32 Aspect, fp32 Near, fp32 Far);

	// Degrees to radians
	F_FORCEINLINE static fp32 DegToRad(fp32 Deg);
	// Radians to degrees
	F_FORCEINLINE static fp32 RadToDeg(fp32 Rad);

	// Returns the world-space forward, right, and up vectors from a view matrix
	static void GetCameraVectors(const FMatrix4& ViewMat, vec3& rFwd, vec3& rRight, vec3& rUp);
};

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	DegToRad
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
fp32 FMathUtil::DegToRad(fp32 Deg)
{
	return Deg * 0.01745329251f;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	RadToDeg
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
fp32 FMathUtil::RadToDeg(fp32 Rad)
{
	return Rad * 57.29577951f;
}


bool	ComputeBarycentricCoordinates(const vec2& p0, const vec2& p1, const vec2& p2, const vec2& p, fp32& w0, fp32& w1, fp32& w2, fp32 eps = 0);
vec3	ComputeSphericalCoordinate(fp32 Radius, fp32 Phi, fp32 Theta);

vec2	ClosestPointOnLine(const vec2& Point, const vec2& LineStartPoint, const vec2& LineEndPoint);
vec3	ClosestPointOnLine(const vec3& Point, const vec3& LineStartPoint, const vec3& LineEndPoint);
vec3	ClosestPointOnPlane(const vec3& Point, const vec3& PlaneOrigin, const vec3& PlaneNormal);
bool	IsPointInsideTriangle(const vec2& p, const vec2& v0, const vec2& v1, const vec2& v2, fp32 Epsilon);
bool	IsPointInsideTriangle(const vec3& p, const vec3& v0, const vec3& v1, const vec3& v2, const vec3& n, fp32 Epsilon);

bool	LineSegmentIntersectionTest(const vec2& s0, const vec2& e0, const vec2& s1, const vec2& e1);

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	GetAngle
// Description: Return the angle between two 2-dimensional vectors
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
template <typename T>
inline T GetAngle(const FVector2<T> &u, const FVector2<T> &v)
{
	return FArcCos(Dot(u, v) / (u.GetLength() * v.GetLength()));
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	GetAngle
// Description: Return the angle between two 3-dimensional vectors
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
template <typename T>
inline T GetAngle(const FVector3<T> &u, const FVector3<T> &v)
{
	return FArcCos(Dot(u, v) / (u.GetLength() * v.GetLength()));
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	FLerp
// Description: Linear interpolation
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
template <typename T1, typename T2>
F_FORCEINLINE T1 FLerp(const T1& a, const T1& b, T2 t)
{
	return T1(a + t * (b - a));
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	FSmoothStep
// Description: Smooth step function from 0 to 1
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
template <typename T>
F_FORCEINLINE T FSmoothStep(T t)
{
	return t*t*(3.0f-2.0f*t);
}
