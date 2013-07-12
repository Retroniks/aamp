// ----------------------------------------------------------------
// File: vectormath.h
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#pragma once

#include <framework/base/base.h>
#include <framework/base/libc.h>
#include "vec2.h"
#include "vec3.h"
#include "mat4.h"

// ----------------------------------------------------------------
// Function:	FVectorMath
// Description: N/A
// ----------------------------------------------------------------
class FVectorMath
{
public:
	// Look-at matrix
	static mat4 LookAt(const vec3& View, const vec3& Up);
	// Look-at matrix
	static mat4 LookAt(const vec3& Position, const vec3& View, const vec3& Up);
	// Orthographic projection matrix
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

	// Return the angle between two 2-dimensional vectors
	template <typename T> static F_FORCEINLINE T GetAngle(const FVector2<T>& u, const FVector2<T>& v);
	// Return the angle between two 3-dimensional vectors
	template <typename T> static F_FORCEINLINE T GetAngle(const FVector3<T>& u, const FVector3<T>& v);
};

// ----------------------------------------------------------------
// Function:	GetAngle
// Description: Return the angle between two 2-dimensional vectors
// ----------------------------------------------------------------
template <typename T>
T FVectorMath::GetAngle(const FVector2<T>& u, const FVector2<T>& v)
{
	return FMath::ArcCos(Dot(u, v) / (u.GetLength() * v.GetLength()));
}

// ----------------------------------------------------------------
// Function:	GetAngle
// Description: Return the angle between two 3-dimensional vectors
// ----------------------------------------------------------------
template <typename T>
T FVectorMath::GetAngle(const FVector3<T>& u, const FVector3<T>& v)
{
	return FMath::ArcCos(Dot(u, v) / (u.GetLength() * v.GetLength()));
}
