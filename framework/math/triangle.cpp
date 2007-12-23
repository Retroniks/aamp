// ----------------------------------------------------------------
// File: triangle.cpp
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#include <framework/base/system.h>
#include "math.h"
#include "triangle.h"
#include "sphere.h"
#include "ray.h"

using namespace NFramework;

// ----------------------------------------------------------------
// Name:		None
// Description: None
// ----------------------------------------------------------------
CTriangle::CTriangle(const vec3 &v0, const vec3 &v1, const vec3 &v2)
{
	m_Vertices[0] = v0;
	m_Vertices[1] = v1;
	m_Vertices[2] = v2;
	m_Tag = 0;

	Rebuild();
}

// ----------------------------------------------------------------
// Name:		Rebuild
// Description: None
// ----------------------------------------------------------------
void CTriangle::Rebuild()
{
	m_Plane = CPlane(m_Vertices[0], m_Vertices[1], m_Vertices[2]);

	m_EdgeNormals[0] = CrossProduct(m_Plane.GetNormal(), m_Vertices[1] - m_Vertices[0]).Normalize();
	m_EdgeNormals[1] = CrossProduct(m_Plane.GetNormal(), m_Vertices[2] - m_Vertices[1]).Normalize();
	m_EdgeNormals[2] = CrossProduct(m_Plane.GetNormal(), m_Vertices[0] - m_Vertices[2]).Normalize();
}

// ----------------------------------------------------------------
// Name:		OverlapsPoint
// Description: None
// ----------------------------------------------------------------
bool CTriangle::OverlapsPoint(const vec3 &Point) const
{
	vec3 v = Point - m_Vertices[0];

	if (v.Dot(m_EdgeNormals[0]) < -0.0001f)
		return false;

	v = Point - m_Vertices[1];

	if (v.Dot(m_EdgeNormals[1]) < -0.0001f)
		return false;

	v = Point - m_Vertices[2];

	if (v.Dot(m_EdgeNormals[2]) < -0.0001f)
		return false;

	return true;
}

// ----------------------------------------------------------------
// Name:		OverlapsRay
// Description: None
// ----------------------------------------------------------------
bool CTriangle::OverlapsRay(const CRay &Ray) const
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

// ----------------------------------------------------------------
// Name:		OverlapsRay
// Description: None
// ----------------------------------------------------------------
bool CTriangle::OverlapsRay(const CRay &Ray, vec3 &rIntersectionPoint) const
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

// ----------------------------------------------------------------
// Name:		OverlapsSphere
// Description: None
// ----------------------------------------------------------------
bool CTriangle::OverlapsSphere(const CSphere &Sphere) const
{
	fp32 Distance = m_Plane.GetNormal().Dot(Sphere.GetPosition()) + m_Plane.GetDistance();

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


// ----------------------------------------------------------------
// Name:		EdgesOverlapsSphere
// Description: None
// ----------------------------------------------------------------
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
	/*
	{
		if (Distances[0] <= Distances[1] && Distances[0] <= Distances[2])
		{
			_Distance = Distances[0];
			_IntersectionNormal = IntersectionNormals[0];
			_IntersectionNormal.Normalize();

			return true;
		}
		else if (Distances[1] <= Distances[0] && Distances[1] <= Distances[2])
		{
			_Distance = Distances[1];
			_IntersectionNormal = IntersectionNormals[1];
			_IntersectionNormal.Normalize();

			return true;
		}
		else if (Distances[2] <= Distances[0] && Distances[2] <= Distances[1])
		{
			_Distance = Distances[2];
			_IntersectionNormal = IntersectionNormals[2];
			_IntersectionNormal.Normalize();

			return true;
		}
	}
	*/

	return false;
}

// ----------------------------------------------------------------
// Name:		Split
// Description: None
// ----------------------------------------------------------------
bool CTriangle::Split(const CPlane &Plane, TVector<vec3> &rPosConvexPoly, TVector<vec3> &rNegConvexPoly) const
{
	int Classification = Plane.ClassifyTriangle(*this);

	if (Plane.ClassifyTriangle(*this) == CPlane::CLASSIFY_INFRONT || Plane.ClassifyTriangle(*this) == CPlane::CLASSIFY_COPLANAR)
	{
		rPosConvexPoly.InsertLast(m_Vertices[0]);
		rPosConvexPoly.InsertLast(m_Vertices[1]);
		rPosConvexPoly.InsertLast(m_Vertices[2]);
		return false;
	}
	else if (Plane.ClassifyTriangle(*this) == CPlane::CLASSIFY_BEHIND)
	{
		rNegConvexPoly.InsertLast(m_Vertices[0]);
		rNegConvexPoly.InsertLast(m_Vertices[1]);
		rNegConvexPoly.InsertLast(m_Vertices[2]);
		return false;
	}
	else if (Plane.ClassifyTriangle(*this) != CPlane::CLASSIFY_CUTS)
		return false;

	int VertexClassification[3];

	for (int i = 0; i < 3; i++)
		VertexClassification[i] = Plane.ClassifyPoint(m_Vertices[i]);

	vec3 IntersectionPoint;

	// Edges
	for (int i = 0; i < 3; i++)
	{
		int i0 = i;
		int i1 = (i + 1) % 3;

		// Edge In Front
		if (VertexClassification[i0] == CPlane::CLASSIFY_INFRONT && VertexClassification[i1] == CPlane::CLASSIFY_INFRONT)
		{
			rPosConvexPoly.InsertUniqueLast(m_Vertices[i0]);
			rPosConvexPoly.InsertUniqueLast(m_Vertices[i1]);
		}
		// Edge Behind
		else if (VertexClassification[i0] == CPlane::CLASSIFY_BEHIND && VertexClassification[i1] == CPlane::CLASSIFY_BEHIND)
		{
			rNegConvexPoly.InsertUniqueLast(m_Vertices[i0]);
			rNegConvexPoly.InsertUniqueLast(m_Vertices[i1]);
		}
		// Edge Coplanar
		else if (VertexClassification[i0] == CPlane::CLASSIFY_COPLANAR && VertexClassification[i1] == CPlane::CLASSIFY_COPLANAR)
		{
			Breakpoint();
		}
		// Edge Cuts
		else
		{
			if (VertexClassification[i1] == CPlane::CLASSIFY_COPLANAR)
			{
				if (VertexClassification[i0] == CPlane::CLASSIFY_INFRONT)
				{
					rPosConvexPoly.InsertUniqueLast(m_Vertices[i0]);
					rPosConvexPoly.InsertUniqueLast(m_Vertices[i1]);
				}
				else
				{
					rNegConvexPoly.InsertUniqueLast(m_Vertices[i0]);
					rNegConvexPoly.InsertUniqueLast(m_Vertices[i1]);
				}
			}
			else if (VertexClassification[i0] == CPlane::CLASSIFY_COPLANAR)
			{
				if (VertexClassification[i1] == CPlane::CLASSIFY_INFRONT)
				{
					rPosConvexPoly.InsertUniqueLast(m_Vertices[i0]);
					rPosConvexPoly.InsertUniqueLast(m_Vertices[i1]);
				}
				else
				{
					rNegConvexPoly.InsertUniqueLast(m_Vertices[i0]);
					rNegConvexPoly.InsertUniqueLast(m_Vertices[i1]);
				}
			}
			else
			{
				Assert(VertexClassification[i0] != VertexClassification[i1]);

				if (VertexClassification[i0] == CPlane::CLASSIFY_INFRONT)
					rPosConvexPoly.InsertUniqueLast(m_Vertices[i0]);
				else
					rNegConvexPoly.InsertUniqueLast(m_Vertices[i0]);

				if (Plane.RayIntersection(CRay(m_Vertices[i0], m_Vertices[i1]), IntersectionPoint))
				{
					rPosConvexPoly.InsertLast(IntersectionPoint);
					rNegConvexPoly.InsertLast(IntersectionPoint);
				}
				else
					Breakpoint();
			}
		}
	}

	return true;
}

/*
	if (_Plane.ClassifyTriangle(*this) != CLASSIFY_CUTS)
		return false;

	int VertexClassification[3];

	for (int i = 0; i < 3; i++)
		VertexClassification[i] = _Plane.ClassifyPoint(m_Vertices[i]);

	vec3 IntersectionPoint;

	// Edges
	for (int i = 0; i < 3; i++)
	{
		int i0 = i;
		int i1 = (i + 1) % 3;

		// Edge In Front
		if (VertexClassification[i0] == CLASSIFY_INFRONT && VertexClassification[i1] == CLASSIFY_INFRONT)
		{
			_rPosConvexPoly.InsertLast(m_Vertices[i0]);
		}
		// Edge Behind
		else if (VertexClassification[i0] == CLASSIFY_BEHIND && VertexClassification[i1] == CLASSIFY_BEHIND)
		{
			_rNegConvexPoly.InsertLast(m_Vertices[i0]);
		}
		// Edge Coplanar
		else if (VertexClassification[i0] == CLASSIFY_COPLANAR && VertexClassification[i1] == CLASSIFY_COPLANAR)
		{
			NFoo::DebugBreak();
		}
		// Edge Cuts
		else
		{
			if (VertexClassification[i1] == CLASSIFY_COPLANAR)
			{
				if (VertexClassification[i0] == CLASSIFY_INFRONT)
				{
					_rPosConvexPoly.InsertLast(m_Vertices[i0]);
					_rPosConvexPoly.InsertLast(m_Vertices[i1]);
				}
				else
				{
					_rNegConvexPoly.InsertLast(m_Vertices[i0]);
					_rNegConvexPoly.InsertLast(m_Vertices[i1]);
				}
			}
			else if (VertexClassification[i0] == CLASSIFY_COPLANAR)
			{
				if (VertexClassification[i1] == CLASSIFY_INFRONT)
					_rPosConvexPoly.InsertLast(m_Vertices[i0]);
				else
					_rNegConvexPoly.InsertLast(m_Vertices[i0]);
			}
			else
			{
				Assert(VertexClassification[i0] != VertexClassification[i1]);

				if (VertexClassification[i0] == CLASSIFY_INFRONT)
					_rPosConvexPoly.InsertLast(m_Vertices[i0]);
				else
					_rNegConvexPoly.InsertLast(m_Vertices[i0]);

				if (_Plane.RayIntersection(CRay(m_Vertices[i0], m_Vertices[i1]), IntersectionPoint))
				{
					_rPosConvexPoly.InsertLast(IntersectionPoint);
					_rNegConvexPoly.InsertLast(IntersectionPoint);
				}
				else
					NFoo::DebugBreak();
			}
		}
	}
*/
