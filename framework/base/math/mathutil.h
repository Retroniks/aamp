// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// File: mathutil.v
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
// Function:	FMath
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
class FMath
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
	// Returns the world-space forward, right, and up vectors from a view matrix
	static void GetCameraVectors(const FMatrix4& ViewMat, vec3& rFwd, vec3& rRight, vec3& rUp);

	// Computes the barycentric coordinates of a triangle where w0 + w1 + w2 == 1
	static bool ComputeArealCoordinates(const vec2& p0, const vec2& p1, const vec2& p2, const vec2& p, fp32& w0, fp32& w1, fp32& w2, fp32 eps = 0);
	// Converts spherical coordinates to cartesian coordinates
	static vec3 ComputeCartesianFromSphericalCoordinate(fp32 Radius, fp32 Phi, fp32 Theta);

	// Computes the closest point on a line to any other point
	static vec2 ComputeClosestPointOnLine(const vec2& Point, const vec2& LineStartPoint, const vec2& LineEndPoint);
	// Computes the closest point on a line to any other point
	static vec3 ComputeClosestPointOnLine(const vec3& Point, const vec3& LineStartPoint, const vec3& LineEndPoint);
	// Computes the closest point on a line to any other point
	static vec3 ComputeClosestPointOnPlane(const vec3& Point, const vec3& PlaneOrigin, const vec3& PlaneNormal);
	// Returns true if the specified point is inside the specified triangle
	static bool IsPointInsideTriangle(const vec2& p, const vec2& v0, const vec2& v1, const vec2& v2, fp32 Epsilon);
	// Returns true if the specified point is inside the specified triangle
	static bool IsPointInsideTriangle(const vec3& p, const vec3& v0, const vec3& v1, const vec3& v2, const vec3& n, fp32 Epsilon);

	// Degrees to radians
	static F_FORCEINLINE fp32 DegToRad(fp32 Deg) { return Deg * 0.01745329251f; }
	// Radians to degrees
	static F_FORCEINLINE fp32 RadToDeg(fp32 Rad) { return Rad * 57.29577951f; }

	// Linear interpolation
	template <typename T1, typename T2> static F_FORCEINLINE T1 Lerp(const T1& a, const T1& b, T2 t);

	// Returns 1 if the Value parameter is greater than or equal to the Edge parameter, otherwise 0
	template <typename T> static T Step(T Edge, T Value);
	// Returns 0 for values less than Min and 1 for values greater than Max. For other values a Sin curve between 0 and 1 is used
	template <typename T> static T SinStep(T Min, T Max, T Value);
	// Returns 0 for values less than Min and 1 for values greater than Max. For other values a boing-like curve is used. This curve goes beyond 1
	template <typename T> static T BoingStep(T Min, T Max, T Value);
	// Returns 0 for values less than Min and 1 for values greater than Max. For other values a smooth Hermite curve between 0 and 1 is used
	template <typename T> static T SmoothStep(T Min, T Max, T Value);

	// Return the angle between two 2-dimensional vectors
	template <typename T> static F_FORCEINLINE T GetAngle(const FVector2<T>& u, const FVector2<T>& v);
	// Return the angle between two 3-dimensional vectors
	template <typename T> static F_FORCEINLINE T GetAngle(const FVector3<T>& u, const FVector3<T>& v);
};

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	GetAngle
// Description: Return the angle between two 2-dimensional vectors
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
template <typename T>
T FMath::GetAngle(const FVector2<T>& u, const FVector2<T>& v)
{
	return FArcCos(Dot(u, v) / (u.GetLength() * v.GetLength()));
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	GetAngle
// Description: Return the angle between two 3-dimensional vectors
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
template <typename T>
T FMath::GetAngle(const FVector3<T>& u, const FVector3<T>& v)
{
	return FArcCos(Dot(u, v) / (u.GetLength() * v.GetLength()));
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	Lerp
// Description: Linear interpolation
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
template <typename T1, typename T2>
T1 FMath::Lerp(const T1& a, const T1& b, T2 t)
{
	return T1(a + t * (b - a));
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	Step
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
template <typename T>
static T FMath::Step(T Edge, T Value)
{
	return Value >= Edge ? T(1) : T(0);
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	SinStep
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
template <typename T>
static T FMath::SinStep(T Min, T Max, T Value)
{
	if (Value <= Min)
		return T(0);
	if (Value >= Max)
		return T(1);

	T t = (Value - Min) / (Max - Min);
	return FSin(T(F_FP64_PIHALF) * t);
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	BoingStep
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
template <typename T>
T FMath::BoingStep(T Min, T Max, T Value)
{
	if (Value <= Min)
		return T(0);
	if (Value >= Max)
		return T(1);

	T t = (Value - Min) / (Max - Min);
	return (FSin(t * (T)F_FP64_PI * ((T)0.2 + (T)2.5 * t * t * t)) * FPow((T)1 - t, (T)2.2) + t) * ((T)1 + ((T)1.2 * ((T)1 - t)));
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	SmoothStep
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
template <typename T>
T FMath::SmoothStep(T Min, T Max, T Value)
{
	if (Value <= Min)
		return T(0);
	if (Value >= Max)
		return T(1);

	T t = (Value - Min) / (Max - Min);
	return t * t * (T(3) - t - t);
}
