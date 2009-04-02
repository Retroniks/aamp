// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// File: triangle.cpp
//
// Copyright (C) Markus Buretorp
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

#include <framework/base/system.h>
#include "linesegment.h"
#include "intersect.h"
#include "triangle.h"
#include "sphere.h"
#include "math.h"

using namespace NFramework;

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	None
// Description: None
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
CTriangle::CTriangle(const vec3 &v0, const vec3 &v1, const vec3 &v2)
{
	m_Vertices[0] = v0;
	m_Vertices[1] = v1;
	m_Vertices[2] = v2;

	Rebuild();
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	Rebuild
// Description: None
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void CTriangle::Rebuild()
{
	m_Plane = CPlane(m_Vertices[0], m_Vertices[1], m_Vertices[2]);

	m_EdgeNormals[0] = Cross(m_Plane.GetNormal(), m_Vertices[1] - m_Vertices[0]);
	m_EdgeNormals[1] = Cross(m_Plane.GetNormal(), m_Vertices[2] - m_Vertices[1]);
	m_EdgeNormals[2] = Cross(m_Plane.GetNormal(), m_Vertices[0] - m_Vertices[2]);
	m_EdgeNormals[0].Normalize();
	m_EdgeNormals[1].Normalize();
	m_EdgeNormals[2].Normalize();

	FW_ASSERT_MSG(m_Plane.Classify(*this) == CPlane::CLASS_INFRONT, "Floating point precision issues");
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	OverlapsPoint
// Description: None
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
bool CTriangle::OverlapsPoint(const vec3 &Point) const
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
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	OverlapsRay
// Description: None
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
bool CTriangle::OverlapsRay(const CLineSegment &Ray) const
{
	if ((m_Plane.GetNormal().Dot(Ray.m_Start) + m_Plane.GetDistance()) * (m_Plane.GetNormal().Dot(Ray.m_End) + m_Plane.GetDistance()) >= 0)
		return false;

	fp32 Numerator   = -m_Plane.GetNormal().Dot(Ray.m_Start) - m_Plane.GetDistance();
	fp32 Denominator =  m_Plane.GetNormal().Dot(Ray.m_Direction);

	vec3 Point;

	Denominator == 0.0f ? Point = Ray.m_Start : Point = Ray.m_Start + Ray.m_Direction * Numerator / Denominator;

	if (OverlapsPoint(Point))
		return true;

	return false;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	OverlapsRay
// Description: None
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
bool CTriangle::OverlapsRay(const CLineSegment &Ray, vec3 &rIntersectionPoint) const
{
	if ((m_Plane.GetNormal().Dot(Ray.m_Start) + m_Plane.GetDistance()) * (m_Plane.GetNormal().Dot(Ray.m_End) + m_Plane.GetDistance()) >= 0)
		return false;

	fp32 Numerator   = -m_Plane.GetNormal().Dot(Ray.m_Start) - m_Plane.GetDistance();
	fp32 Denominator =  m_Plane.GetNormal().Dot(Ray.m_Direction);

	Denominator == 0.0f ? rIntersectionPoint = Ray.m_Start : rIntersectionPoint = Ray.m_Start + Ray.m_Direction * (Numerator / Denominator);

	if (OverlapsPoint(rIntersectionPoint))
		return true;

	return false;
}
*/

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	OverlapsSphere
// Description: None
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
bool CTriangle::OverlapsSphere(const CSphere &Sphere) const
{
	fp32 Distance = Dot(m_Plane.GetNormal(), Sphere.GetPosition()) + m_Plane.GetDistance();

	if (Abs(Distance) < Sphere.GetRadius())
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


// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	EdgesOverlapsSphere
// Description: None
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
bool CTriangle::EdgesOverlapsSphere(const CSphere &Sphere) const
{
	vec3 IntersectionNormals[3];
	fp32 Distances[3];

	IntersectionNormals[0] = Sphere.GetPosition() - ClosestPointOnLine(Sphere.GetPosition(), m_Vertices[0], m_Vertices[1]);
	IntersectionNormals[1] = Sphere.GetPosition() - ClosestPointOnLine(Sphere.GetPosition(), m_Vertices[1], m_Vertices[2]);
	IntersectionNormals[2] = Sphere.GetPosition() - ClosestPointOnLine(Sphere.GetPosition(), m_Vertices[2], m_Vertices[0]);

	Distances[0] = IntersectionNormals[0].GetLength();
	Distances[1] = IntersectionNormals[1].GetLength();
	Distances[2] = IntersectionNormals[2].GetLength();

	if (Distances[0] < Sphere.GetRadius() || Distances[1] < Sphere.GetRadius() || Distances[2] < Sphere.GetRadius())
		return true;

	return false;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	Split
// Description: None
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void CTriangle::Split(const CPlane &Plane, TArray<vec3> &rPosConvexPoly, TArray<vec3> &rNegConvexPoly) const
{
	CPlane::EClass PolyClass = Plane.Classify(*this);

	if (PolyClass == CPlane::CLASS_INFRONT)
	{
		rPosConvexPoly.PushBack(m_Vertices[0]);
		rPosConvexPoly.PushBack(m_Vertices[1]);
		rPosConvexPoly.PushBack(m_Vertices[2]);
	}
	else if (PolyClass == CPlane::CLASS_BEHIND)
	{
		rNegConvexPoly.PushBack(m_Vertices[0]);
		rNegConvexPoly.PushBack(m_Vertices[1]);
		rNegConvexPoly.PushBack(m_Vertices[2]);
	}
	else if (PolyClass != CPlane::CLASS_CUTS)
		return;

	SRayIntersection Intersect;
	CPlane::EClass pVertexClass[3];

	for (int i = 0; i < 3; i++)
		pVertexClass[i] = Plane.Classify(m_Vertices[i]);

	// Edges
	for (int i = 0; i < 3; i++)
	{
		int i0 = i;
		int i1 = (i + 1) % 3;

		// Edge In Front
		if (pVertexClass[i0] == CPlane::CLASS_INFRONT && pVertexClass[i1] == CPlane::CLASS_INFRONT)
		{
			InsertUnique(rPosConvexPoly, m_Vertices[i0]);
			InsertUnique(rPosConvexPoly, m_Vertices[i1]);
		}
		// Edge Behind
		else if (pVertexClass[i0] == CPlane::CLASS_BEHIND && pVertexClass[i1] == CPlane::CLASS_BEHIND)
		{
			InsertUnique(rNegConvexPoly, m_Vertices[i0]);
			InsertUnique(rNegConvexPoly, m_Vertices[i1]);
		}
		// Edge Cuts
		else
		{
			FW_ASSERT(pVertexClass[i0] != pVertexClass[i1]);

			if (pVertexClass[i0] == CPlane::CLASS_INFRONT)
				InsertUnique(rPosConvexPoly, m_Vertices[i0]);
			else
				InsertUnique(rNegConvexPoly, m_Vertices[i0]);

			CLineSegment LineSegment(m_Vertices[i0], m_Vertices[i1]);

			if (QueryIntersection(LineSegment, Plane, Intersect))
			{
				fp32 Weight = Intersect.m_Distance / LineSegment.GetLength();

				//// Avoid creating too narrow polygons
				//if (Weight < 1e-3f)
				//{
				//	if (aVertexClassification[i0] == CPlane::CLASS_INFRONT)
				//		InsertUnique(rNegConvexPoly, Intersect.m_Position);
				//	else
				//		InsertUnique(rPosConvexPoly, Intersect.m_Position);
				//}
				//else if (Weight > 1.0f - 1e-3f)
				//{
				//	if (aVertexClassification[i0] == CPlane::CLASS_INFRONT)
				//		InsertUnique(rPosConvexPoly, Intersect.m_Position);
				//	else
				//		InsertUnique(rNegConvexPoly, Intersect.m_Position);
				//}
				//else
				{
					InsertUnique(rPosConvexPoly, Intersect.m_Position);
					InsertUnique(rNegConvexPoly, Intersect.m_Position);
				}
			}
			else
				FW_BREAKPOINT();
		}
	}
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	InsertUnique
// Description: None
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
bool CTriangle::InsertUnique(TArray<vec3> &v, const vec3& e) const
{
	if (v.Find(e) != -1)
		return false;

	v.PushBack(e);
	return true;
}
