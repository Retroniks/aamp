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
// Class:		FLineIntersection
// Description: N/A
// ----------------------------------------------------------------
struct FLineIntersection
{
	// Position of the intersection
	vec3 m_Position;
	// Normal of the intersection
	vec3 m_Normal;
	// Distance to the intersection
	fp32 m_Distance;
};

// ----------------------------------------------------------------
// Function:	FVectorMath
// Description: N/A
// ----------------------------------------------------------------
class FVectorMath
{
public:
	// Returns the world-space forward, right, and up vectors from a view matrix
	static void GetCameraVectors(const FMatrix4& ViewMat, vec3& rFwd, vec3& rRight, vec3& rUp);
	// Returns the euler angles of an rotation matrix
	static void GetMatrixEulerAngles(const FMatrix4& Mat, fp32& rAngleX, fp32& rAngleY, fp32& rAngleZ);

	// Look-at matrix
	static mat4 ConstructLookAtMatrix(const vec3& View, const vec3& Up);
	// Look-at matrix
	static mat4 ConstructLookAtMatrix(const vec3& Position, const vec3& View, const vec3& Up);
	// Orthographic projection matrix
	static mat4 ConstructProjectionOrthographicMatrix(fp32 XMin, fp32 XMax, fp32 YMin, fp32 YMax, fp32 ZMin, fp32 ZMax);
	// Perspective projection matrix
	static mat4 ConstructProjectionPerspectiveMatrix(fp32 Fov, fp32 Aspect, fp32 Near, fp32 Far);

	// Computes the areal or barycentric coordinates within a triangle where w0 + w1 + w2 == 1
	static bool ComputeArealCoordinates(const vec2& p0, const vec2& p1, const vec2& p2, const vec2& p, fp32& w0, fp32& w1, fp32& w2, fp32 eps = 0);
	// Converts spherical coordinates to cartesian coordinates
	static vec3 ComputeCartesianFromSphericalCoordinate(fp32 Radius, fp32 Phi, fp32 Theta);

	// Computes the intersection of a line and a plane, returns true if hit otherwise false
	static bool IntersectLinePlane(const class FLineSegment&, const class FPlane&, FLineIntersection&);
	// Computes the intersection of a line and a sphere, returns true if hit otherwise false
	static bool IntersectLineSphere(const class FLineSegment&, const class FSphere&, FLineIntersection&);
	// Computes the intersection of a line and an axis-alined bounding box, returns true if hit otherwise false
	static bool IntersectLineBoundBox(const class FLineSegment&, const class FBoundBox&, FLineIntersection&);

	// Returns the angle between two 2-dimensional vectors
	template <typename T> static F_FORCEINLINE T GetAngle(const FVector2<T>& u, const FVector2<T>& v);
	// Returns the angle between two 3-dimensional vectors
	template <typename T> static F_FORCEINLINE T GetAngle(const FVector3<T>& u, const FVector3<T>& v);
};

// ----------------------------------------------------------------
// Function:	GetAngle
// Description: Returns the angle between two 2-dimensional vectors
// ----------------------------------------------------------------
template <typename T>
T FVectorMath::GetAngle(const FVector2<T>& u, const FVector2<T>& v)
{
	return FMath::ArcCos(Dot(u, v) / (u.GetLength() * v.GetLength()));
}

// ----------------------------------------------------------------
// Function:	GetAngle
// Description: Returns the angle between two 3-dimensional vectors
// ----------------------------------------------------------------
template <typename T>
T FVectorMath::GetAngle(const FVector3<T>& u, const FVector3<T>& v)
{
	return FMath::ArcCos(Dot(u, v) / (u.GetLength() * v.GetLength()));
}
