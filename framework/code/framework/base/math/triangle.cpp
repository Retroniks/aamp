// ----------------------------------------------------------------
// File: triangle.cpp
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#if 0

#include "linesegment.h"
#include "vectormath.h"
#include "intersect.h"
#include "triangle.h"
#include "sphere.h"

// ----------------------------------------------------------------
// Function:	FTriangle
// Description:	N/A
// ----------------------------------------------------------------
FTriangle::FTriangle(const vec3& v0, const vec3& v1, const vec3& v2)
{
	m_Vertices[0] = v0;
	m_Vertices[1] = v1;
	m_Vertices[2] = v2;

	Rebuild();
}

// ----------------------------------------------------------------
// Function:	Rebuild
// Description:	N/A
// ----------------------------------------------------------------
void FTriangle::Rebuild()
{
	m_Plane = FPlane(m_Vertices[0], m_Vertices[1], m_Vertices[2]);

	m_EdgeNormals[0] = Cross(m_Plane.GetNormal(), m_Vertices[1] - m_Vertices[0]);
	m_EdgeNormals[1] = Cross(m_Plane.GetNormal(), m_Vertices[2] - m_Vertices[1]);
	m_EdgeNormals[2] = Cross(m_Plane.GetNormal(), m_Vertices[0] - m_Vertices[2]);
	m_EdgeNormals[0].Normalize();
	m_EdgeNormals[1].Normalize();
	m_EdgeNormals[2].Normalize();

	F_ASSERT_MSG(m_Plane.Classify(*this) == FPlane::CLASS_INFRONT, "Floating point precision issues");
}

// ----------------------------------------------------------------
// Function:	OverlapsPoint
// Description:	N/A
// ----------------------------------------------------------------
bool FTriangle::OverlapsPoint(const vec3& Point) const
{
	vec3 v = Point - m_Vertices[0];

	if (Dot(v, m_EdgeNormals[0]) < -0.0001f)
		return false;

	v = Point - m_Vertices[1];

	if (Dot(v, m_EdgeNormals[1]) < -0.0001f)
		return false;

	v = Point - m_Vertices[2];

	if (Dot(v, m_EdgeNormals[2]) < -0.0001f)
		return false;

	return true;
}
/*
// ----------------------------------------------------------------
// Function:	OverlapsRay
// Description:	N/A
// ----------------------------------------------------------------
bool FTriangle::OverlapsRay(const FLineSegment &Ray) const
{
	if ((m_Plane.GetNormal().Dot(Ray.m_Start) + m_Plane.GetDistance()) * (m_Plane.GetNormal().Dot(Ray.m_End) + m_Plane.GetDistance()) >= 0)
		return false;

	float32 Numerator = -m_Plane.GetNormal().Dot(Ray.m_Start) - m_Plane.GetDistance();
	float32 Denominator =  m_Plane.GetNormal().Dot(Ray.m_Direction);

	vec3 Point;

	Denominator == 0.0f ? Point = Ray.m_Start : Point = Ray.m_Start + Ray.m_Direction * Numerator / Denominator;

	if (OverlapsPoint(Point))
		return true;

	return false;
}

// ----------------------------------------------------------------
// Function:	OverlapsRay
// Description:	N/A
// ----------------------------------------------------------------
bool FTriangle::OverlapsRay(const FLineSegment &Ray, vec3 &rIntersectionPoint) const
{
	if ((m_Plane.GetNormal().Dot(Ray.m_Start) + m_Plane.GetDistance()) * (m_Plane.GetNormal().Dot(Ray.m_End) + m_Plane.GetDistance()) >= 0)
		return false;

	float32 Numerator = -m_Plane.GetNormal().Dot(Ray.m_Start) - m_Plane.GetDistance();
	float32 Denominator =  m_Plane.GetNormal().Dot(Ray.m_Direction);

	Denominator == 0.0f ? rIntersectionPoint = Ray.m_Start : rIntersectionPoint = Ray.m_Start + Ray.m_Direction * (Numerator / Denominator);

	if (OverlapsPoint(rIntersectionPoint))
		return true;

	return false;
}
*/

// ----------------------------------------------------------------
// Function:	OverlapsSphere
// Description:	N/A
// ----------------------------------------------------------------
bool FTriangle::OverlapsSphere(const FSphere& Sphere) const
{
	float32 Distance = Dot(m_Plane.GetNormal(), Sphere.GetPosition()) + m_Plane.GetDistance();

	if (FMath::Abs(Distance) < Sphere.GetRadius())
	{
		// Collides with the plane
		if (OverlapsPoint(Sphere.GetPosition()))
		{
//			_IntersectionNormal = _Normal;
//			_Distance = Distance;

			return true;
		}
		// Collides with an edge
		else if (EdgesOverlapsSphere(Sphere))
			return true;
	}

	return false;
}


// ----------------------------------------------------------------
// Function:	EdgesOverlapsSphere
// Description:	N/A
// ----------------------------------------------------------------
bool FTriangle::EdgesOverlapsSphere(const FSphere& Sphere) const
{
	vec3 IntersectionNormals[3];
	float32 Distances[3];

	IntersectionNormals[0] = Sphere.GetPosition() - FVectorMath::ComputeClosestPointOnLine(Sphere.GetPosition(), m_Vertices[0], m_Vertices[1]);
	IntersectionNormals[1] = Sphere.GetPosition() - FVectorMath::ComputeClosestPointOnLine(Sphere.GetPosition(), m_Vertices[1], m_Vertices[2]);
	IntersectionNormals[2] = Sphere.GetPosition() - FVectorMath::ComputeClosestPointOnLine(Sphere.GetPosition(), m_Vertices[2], m_Vertices[0]);

	Distances[0] = IntersectionNormals[0].GetNum();
	Distances[1] = IntersectionNormals[1].GetNum();
	Distances[2] = IntersectionNormals[2].GetNum();

	if (Distances[0] < Sphere.GetRadius() || Distances[1] < Sphere.GetRadius() || Distances[2] < Sphere.GetRadius())
		return true;

	return false;
}

// ----------------------------------------------------------------
// Function:	Split
// Description:	N/A
// ----------------------------------------------------------------
void FTriangle::Split(const FPlane& Plane, FArray<vec3> &rPosConvexPoly, FArray<vec3> &rNegConvexPoly) const
{
	FPlane::EObjectClassification PolyClass = Plane.Classify(*this);

	if (PolyClass == FPlane::CLASS_INFRONT)
	{
		rPosConvexPoly.PushBack(m_Vertices[0]);
		rPosConvexPoly.PushBack(m_Vertices[1]);
		rPosConvexPoly.PushBack(m_Vertices[2]);
	}
	else if (PolyClass == FPlane::CLASS_BEHIND)
	{
		rNegConvexPoly.PushBack(m_Vertices[0]);
		rNegConvexPoly.PushBack(m_Vertices[1]);
		rNegConvexPoly.PushBack(m_Vertices[2]);
	}
	else if (PolyClass != FPlane::CLASS_CUTS)
		return;

	FRayIntersection Intersection;
	FPlane::EObjectClassification pVertexClass[3];

	for (int i = 0; i < 3; i++)
		pVertexClass[i] = Plane.Classify(m_Vertices[i]);

	// Edges
	for (int i = 0; i < 3; i++)
	{
		int i0 = i;
		int i1 = (i + 1) % 3;

		// Edge In Front
		if (pVertexClass[i0] == FPlane::CLASS_INFRONT && pVertexClass[i1] == FPlane::CLASS_INFRONT)
		{
			InsertUnique(rPosConvexPoly, m_Vertices[i0]);
			InsertUnique(rPosConvexPoly, m_Vertices[i1]);
		}
		// Edge Behind
		else if (pVertexClass[i0] == FPlane::CLASS_BEHIND && pVertexClass[i1] == FPlane::CLASS_BEHIND)
		{
			InsertUnique(rNegConvexPoly, m_Vertices[i0]);
			InsertUnique(rNegConvexPoly, m_Vertices[i1]);
		}
		// Edge Cuts
		else
		{
			F_ASSERT(pVertexClass[i0] != pVertexClass[i1]);

			if (pVertexClass[i0] == FPlane::CLASS_INFRONT)
				InsertUnique(rPosConvexPoly, m_Vertices[i0]);
			else
				InsertUnique(rNegConvexPoly, m_Vertices[i0]);

			FLineSegment LineSegment(m_Vertices[i0], m_Vertices[i1]);

			if (FQueryIntersection(LineSegment, Plane, Intersection))
			{
				float32 Weight = Intersection.m_Distance / LineSegment.GetNum();

				//// Avoid creating too narrow polygons
				//if (Weight < 1e-3f)
				//{
				//	if (VertexClassification[i0] == FPlane::CLASS_INFRONT)
				//		InsertUnique(rNegConvexPoly, Intersection.m_Position);
				//	else
				//		InsertUnique(rPosConvexPoly, Intersection.m_Position);
				//}
				//else if (Weight > 1.0f - 1e-3f)
				//{
				//	if (VertexClassification[i0] == FPlane::CLASS_INFRONT)
				//		InsertUnique(rPosConvexPoly, Intersection.m_Position);
				//	else
				//		InsertUnique(rNegConvexPoly, Intersection.m_Position);
				//}
				//else
				{
					InsertUnique(rPosConvexPoly, Intersection.m_Position);
					InsertUnique(rNegConvexPoly, Intersection.m_Position);
				}
			}
			else
				F_BREAKPOINT;
		}
	}
}

// ----------------------------------------------------------------
// Function:	InsertUnique
// Description:	N/A
// ----------------------------------------------------------------
bool FTriangle::InsertUnique(FArray<vec3> &v, const vec3& e) const
{
	if (v.Find(e) != -1)
		return false;

	v.PushBack(e);
	return true;
}

#endif
