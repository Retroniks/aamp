// ----------------------------------------------------------------
// File: vectormath.h
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#pragma once

#include <framework/base/base.h>
#include "interval.h"
#include "vec2.h"
#include "vec3.h"
#include "mat4.h"
#include "quaternion.h"

template <typename T> class FPlane;

// ----------------------------------------------------------------
// Class:		FLineIntersection
// Description:	N/A
// ----------------------------------------------------------------
struct FLineIntersection
{
	// Position of the intersection
	vec3 m_Position;
	// Normal of the intersection
	vec3 m_Normal;
	// Distance to the intersection
	float32 m_Distance;
};

// ----------------------------------------------------------------
// Function:	FVectorMath
// Description:	N/A
// ----------------------------------------------------------------
class FVectorMath
{
public:
	// Look-at matrix
	static mat4 ConstructLookAtMatrix(const vec3& View, const vec3& Up);
	// Look-at matrix
	static mat4 ConstructLookAtMatrix(const vec3& Position, const vec3& View, const vec3& Up);
	// Orthographic projection matrix
	static mat4 ConstructOrthographicProjectionMatrix(float32 XMin, float32 XMax, float32 YMin, float32 YMax, float32 ZMin, float32 ZMax);
	// Perspective projection matrix
	static mat4 ConstructPerspectiveProjectionMatrix(float32 FieldOfView, float32 Aspect, float32 Near, float32 Far);

	// Converts a quaternion to a 4x4 rotation matrix
	template <typename T> static FMatrix4x4<T> ConvertQuaternionToMatrix4x4(const FQuaternion<T>& Quat);

	// Computes the areal or barycentric coordinates within a triangle where w0 + w1 + w2 == 1
	template <typename T> static bool ComputeArealCoordinates(const FVector2<T>& p0, const FVector2<T>& p1, const FVector2<T>& p2, const FVector2<T>& p, T& w0, T& w1, T& w2, T eps = 0);
	// Converts spherical coordinates to cartesian coordinates
	template <typename T> static FVector3<T> ComputeCartesianFromSphericalCoordinate(T Radius, T Phi, T Theta);

	// Computes the intersection of a line and a plane, returns true if hit otherwise false
	static bool IntersectLinePlane(const class FLineSegment&, const FPlane<float32>&, FLineIntersection&);
	// Computes the intersection of a line and a sphere, returns true if hit otherwise false
	static bool IntersectLineSphere(const class FLineSegment&, const class FSphere&, FLineIntersection&);
	// Computes the intersection of a line and an axis-alined bounding box, returns true if hit otherwise false
	static bool IntersectLineBoundBox(const class FLineSegment&, const class FBoundBox&, FLineIntersection&);
	// Returns true if the two 2D convex polygons are overlapping
	template <typename T> static bool IntersectPolygonPolygon2D(const FVector2<T>* pVerticesA, int nVerticesA, const FVector2<T>* pVerticesB, int nVerticesB, T Epsilon = 0);

	// Returns the world-space forward, right and up vectors from a view matrix
	static void GetCameraVectors(const mat4& ViewMat, vec3& rFwd, vec3& rRight, vec3& rUp);
	// Returns the euler angles of an rotation matrix
	static void GetMatrixEulerAngles(const mat4& Mat, float32& rAngleX, float32& rAngleY, float32& rAngleZ);
	// Returns the angle between two 2-dimensional vectors
	template <typename T> static T GetAngle(const FVector2<T>& u, const FVector2<T>& v);
	// Returns the angle between two 3-dimensional vectors
	template <typename T> static T GetAngle(const FVector3<T>& u, const FVector3<T>& v);
	// Returns a vector that is orthogonal to the input vector. Note that the length will be different
	template <typename T> static void GetOrthonormalBasis(const FVector3<T>& Normal, FVector3<T>& rAxis0, FVector3<T>& rAxis1);

private:
	// Helper function for IntersectPolygonPolygon2D
	template <typename T> static FInterval<T> ProjectPolygon2D(const FVector2<T>* pVertices, int nVertices, const FVector2<T>& Axis);
};

// ----------------------------------------------------------------
// Function:	ConvertQuaternionToMatrix4x4
// Description:	N/A
// ----------------------------------------------------------------
template<typename T>
F_INLINE FMatrix4x4<T> FVectorMath::ConvertQuaternionToMatrix4x4(const FQuaternion<T>& Quat)
{
	const T xx = Quat.x * Quat.x;
	const T xy = Quat.x * Quat.y;
	const T xz = Quat.x * Quat.z;
	const T xw = Quat.x * Quat.w;
	const T yy = Quat.y * Quat.y;
	const T yz = Quat.y * Quat.z;
	const T yw = Quat.y * Quat.w;
	const T zz = Quat.z * Quat.z;
	const T zw = Quat.z * Quat.w;

	FMatrix4x4<T> M;

	M[0][0] = T(1) - T(2) * (yy + zz);
	M[1][0] = T(2) * (xy - zw);
	M[2][0] = T(2) * (xz + yw);
	M[3][0] = T(0);
	M[0][1] = T(2) * (xy + zw);
	M[1][1] = T(1) - T(2) * (xx + zz);
	M[2][1] = T(2) * (yz - xw);
	M[3][1] = T(0);
	M[0][2] = T(2) * (xz - yw);
	M[1][2] = T(2) * (yz + xw);
	M[2][2] = T(1) - T(2) * (xx + yy);
	M[3][2] = T(0);
	M[0][3] = T(0);
	M[1][3] = T(0);
	M[2][3] = T(0);
	M[3][3] = T(1);

	return M;
}

// ----------------------------------------------------------------
// Function:	ComputeArealCoordinates
// Description:	N/A
// ----------------------------------------------------------------
template <typename T>
bool FVectorMath::ComputeArealCoordinates(const FVector2<T>& p0, const FVector2<T>& p1, const FVector2<T>& p2, const FVector2<T>& p, T& w0, T& w1, T& w2, T eps)
{
	const FVector2<T> e10 = p1 - p0;
	const FVector2<T> e20 = p2 - p0;

	const T i = (e10.y * e20.x - e10.x * e20.y);
	const T j = (e20.y * e10.x - e20.x * e10.y);

	if (i == 0 || j == 0)
		return false;

	const FVector2<T> v = p - p0;

	w1 = (v.y * e20.x - v.x * e20.y) / i;
	if (w1 < eps)
		return false;

	w2 = (v.y * e10.x - v.x * e10.y) / j;
	if (w2 < eps)
		return false;

	w0 = T(1.0) - w1 - w2;
	if (w0 < eps)
		return false;

	return true;
}

// ----------------------------------------------------------------
// Function:	ComputeSphericalCoordinate
// Description:	N/A
// ----------------------------------------------------------------
template <typename T>
FVector3<T> FVectorMath::ComputeCartesianFromSphericalCoordinate(T Radius, T Phi, T Theta)
{
	const T SinPhi = FMath::Sin(Phi);
	return FVector3<T>(Radius * FMath::Cos(Theta) * SinPhi, Radius * FMath::Cos(Phi), Radius * FMath::Sin(Theta) * SinPhi);
}

// ----------------------------------------------------------------
// Function:	GetAngle
// Description:	Returns the angle between two 2-dimensional vectors
// ----------------------------------------------------------------
template <typename T>
T FVectorMath::GetAngle(const FVector2<T>& u, const FVector2<T>& v)
{
	return FMath::ACos(FVector2<T>::Dot(u, v) / (FVector2<T>::Length(u) * FVector2<T>::Length(v)));
}

// ----------------------------------------------------------------
// Function:	GetAngle
// Description:	Returns the angle between two 3-dimensional vectors
// ----------------------------------------------------------------
template <typename T>
T FVectorMath::GetAngle(const FVector3<T>& u, const FVector3<T>& v)
{
	return FMath::ACos(FVector3<T>::Dot(u, v) / (FVector3<T>::Length(u) * FVector3<T>::Length(v)));
}

// ----------------------------------------------------------------
// Function:	GetOrthonormalBasis
// Description:	N/A
// ----------------------------------------------------------------
template <typename T>
void FVectorMath::GetOrthonormalBasis(const FVector3<T>& Normal, FVector3<T>& rBasis0, FVector3<T>& rBasis1)
{
	// Journal of Computer Graphics Techniques - Building an Orthonormal Basis, Revisited
	const T Sign = FMath::Sign(Normal.z);
	const T a = T(-1.0) / (Sign + Normal.z);
	const T b = Normal.x * Normal.y * a;
	rBasis0 = FVector3<T>(T(1.0) + Sign * Normal.x * Normal.x * a, Sign * b, -Sign * Normal.x);
	rBasis1 = FVector3<T>(b, Sign + Normal.y * Normal.y * a, -Normal.y);

	/*
	const T x = FMath::Abs(Normal.x);
	const T y = FMath::Abs(Normal.y);
	const T z = FMath::Abs(Normal.z);

	if (y > x && y > z)
		rBasis0 = FVector3<T>::OrthoNormalize(FVector3<T>(1, 0, 0), Normal);
	else
		rBasis0 = FVector3<T>::OrthoNormalize(FVector3<T>(0, 1, 0), Normal);

	rBasis1 = FVector3<T>::Cross(Normal, rBasis0);
	*/
}

// ----------------------------------------------------------------
// Function:	IntersectPolygonPolygon2D
// Description:	N/A
// ----------------------------------------------------------------
template <typename T>
bool FVectorMath::IntersectPolygonPolygon2D(const FVector2<T>* pVerticesA, int nVerticesA, const FVector2<T>* pVerticesB, int nVerticesB, T Epsilon)
{
	struct LPolygon
	{
		const FVector2<T>* m_pVertices;
		int m_nVertices;
	} aPolygons[2] = {
		{ pVerticesA, nVerticesA },
		{ pVerticesB, nVerticesB }
	};

	for (int iPolygon = 0; iPolygon < 2; iPolygon++)
	{
		const LPolygon& Polygon = aPolygons[iPolygon];

		for (int iVertex = 0; iVertex < Polygon.m_nVertices; iVertex++)
		{
			const FVector2<T>& v0 = Polygon.m_pVertices[iVertex];
			const FVector2<T>& v1 = Polygon.m_pVertices[(iVertex == Polygon.m_nVertices - 1) ? 0 : (iVertex + 1)];
			const FVector2<T> Edge = v1 - v0;
			const FVector2<T> Axis = FVector2<T>(-Edge.y, Edge.x);

			const FInterval<T> ProjectionA = ProjectPolygon2D<T>(pVerticesA, nVerticesA, Axis);
			const FInterval<T> ProjectionB = ProjectPolygon2D<T>(pVerticesB, nVerticesB, Axis);

			if (!ProjectionA.Overlaps(ProjectionB, Epsilon))
				return false;
		}
	}

	return true;
}

// ----------------------------------------------------------------
// Function:	ProjectPolygon2D
// Description:	N/A
// ----------------------------------------------------------------
template <typename T>
FInterval<T> FVectorMath::ProjectPolygon2D(const FVector2<T>* pVertices, int nVertices, const FVector2<T>& Axis)
{
	T Min = FVector2<T>::Dot(Axis, pVertices[0]);
	T Max = Min;

	for (int i = 1; i < nVertices; i++)
	{
		const T Projection = FVector2<T>::Dot(Axis, pVertices[i]);
		if (Projection < Min)
			Min = Projection;
		else if (Projection > Max)
			Max = Projection;
	}

	return FInterval<T>(Min, Max);
}
