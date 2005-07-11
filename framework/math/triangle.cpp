// ----------------------------------------------------------------
// File: triangle.cpp
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#include "math.h"
#include "triangle.h"
#include "sphere.h"
#include "ray.h"

using namespace NMath;

// ----------------------------------------------------------------
// Name:		None
// Description: None
// ----------------------------------------------------------------
CTriangle::CTriangle(const vec3 &_v0, const vec3 &_v1, const vec3 &_v2)
{
	m_Vertices[0] = _v0;
	m_Vertices[1] = _v1;
	m_Vertices[2] = _v2;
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

	m_EdgeNormals[0] = CrossProduct(m_Plane.Normal(), m_Vertices[1] - m_Vertices[0]).Normalize();
	m_EdgeNormals[1] = CrossProduct(m_Plane.Normal(), m_Vertices[2] - m_Vertices[1]).Normalize();
	m_EdgeNormals[2] = CrossProduct(m_Plane.Normal(), m_Vertices[0] - m_Vertices[2]).Normalize();
}

// ----------------------------------------------------------------
// Name:		OverlapsPoint
// Description: None
// ----------------------------------------------------------------
bool CTriangle::OverlapsPoint(const vec3 &_Point) const
{
	vec3 v = _Point - m_Vertices[0];

	if (v.Dot(m_EdgeNormals[0]) < -0.0001f)
		return false;

	v = _Point - m_Vertices[1];

	if (v.Dot(m_EdgeNormals[1]) < -0.0001f)
		return false;

	v = _Point - m_Vertices[2];

	if (v.Dot(m_EdgeNormals[2]) < -0.0001f)
		return false;

	return true;
}

// ----------------------------------------------------------------
// Name:		OverlapsRay
// Description: None
// ----------------------------------------------------------------
bool CTriangle::OverlapsRay(const CRay &_Ray) const
{
	if ((m_Plane.Normal().Dot(_Ray.m_Start) + m_Plane.Distance()) * (m_Plane.Normal().Dot(_Ray.m_End) + m_Plane.Distance()) >= 0)
		return false;

	fp32 Numerator   = -m_Plane.Normal().Dot(_Ray.m_Start) - m_Plane.Distance();
	fp32 Denominator =  m_Plane.Normal().Dot(_Ray.m_Direction);
	vec3 Point;

	Denominator == 0.0f ? Point = _Ray.m_Start : Point = _Ray.m_Start + _Ray.m_Direction * (Numerator / Denominator);

	if (OverlapsPoint(Point))
		return true;

	return false;
}

// ----------------------------------------------------------------
// Name:		OverlapsRay
// Description: None
// ----------------------------------------------------------------
bool CTriangle::OverlapsRay(const CRay &_Ray, vec3 &_rIntersectionPoint) const
{
	if ((m_Plane.Normal().Dot(_Ray.m_Start) + m_Plane.Distance()) * (m_Plane.Normal().Dot(_Ray.m_End) + m_Plane.Distance()) >= 0)
		return false;

	fp32 Numerator   = -m_Plane.Normal().Dot(_Ray.m_Start) - m_Plane.Distance();
	fp32 Denominator =  m_Plane.Normal().Dot(_Ray.m_Direction);

	Denominator == 0.0f ? _rIntersectionPoint = _Ray.m_Start : _rIntersectionPoint = _Ray.m_Start + _Ray.m_Direction * (Numerator / Denominator);

	if (OverlapsPoint(_rIntersectionPoint))
		return true;

	return false;
}

// ----------------------------------------------------------------
// Name:		OverlapsSphere
// Description: None
// ----------------------------------------------------------------
bool CTriangle::OverlapsSphere(const CSphere &_Sphere) const
{
	fp32 Distance = m_Plane.Normal().Dot(_Sphere.Position()) + m_Plane.Distance();

	if (NMath::Abs(Distance) < _Sphere.Radius())
	{
		// Collides with the plane
		if (OverlapsPoint(_Sphere.Position()))
		{
//			_IntersectionNormal = _Normal;
//			_Distance = Distance;

			return true;
		}
		// Collides with an edge
		else if (EdgesOverlapsSphere(_Sphere))
			return true;
	}

	return false;
}


// ----------------------------------------------------------------
// Name:		EdgesOverlapsSphere
// Description: None
// ----------------------------------------------------------------
bool CTriangle::EdgesOverlapsSphere(const CSphere &_Sphere) const
{
	vec3 IntersectionNormals[3];
	fp32 Distances[3];

	IntersectionNormals[0] = _Sphere.Position() - ClosestPointOnLine(_Sphere.Position(), m_Vertices[0], m_Vertices[1]);
	IntersectionNormals[1] = _Sphere.Position() - ClosestPointOnLine(_Sphere.Position(), m_Vertices[1], m_Vertices[2]);
	IntersectionNormals[2] = _Sphere.Position() - ClosestPointOnLine(_Sphere.Position(), m_Vertices[2], m_Vertices[0]);

	Distances[0] = IntersectionNormals[0].Length();
	Distances[1] = IntersectionNormals[1].Length();
	Distances[2] = IntersectionNormals[2].Length();

	if (Distances[0] < _Sphere.Radius() || Distances[1] < _Sphere.Radius() || Distances[2] < _Sphere.Radius())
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
bool CTriangle::Split(const CPlane &_Plane, TVector<vec3> &_rPosConvexPoly, TVector<vec3> &_rNegConvexPoly) const
{
	int Classification = _Plane.ClassifyTriangle(*this);

	if (_Plane.ClassifyTriangle(*this) == EClassify_InFront || _Plane.ClassifyTriangle(*this) == EClassify_Coplanar)
	{
		_rPosConvexPoly.InsertLast(m_Vertices[0]);
		_rPosConvexPoly.InsertLast(m_Vertices[1]);
		_rPosConvexPoly.InsertLast(m_Vertices[2]);
		return false;
	}
	else if (_Plane.ClassifyTriangle(*this) == EClassify_Behind)
	{
		_rNegConvexPoly.InsertLast(m_Vertices[0]);
		_rNegConvexPoly.InsertLast(m_Vertices[1]);
		_rNegConvexPoly.InsertLast(m_Vertices[2]);
		return false;
	}
	else if (_Plane.ClassifyTriangle(*this) != EClassify_Cuts)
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
		if (VertexClassification[i0] == EClassify_InFront && VertexClassification[i1] == EClassify_InFront)
		{
			_rPosConvexPoly.InsertUniqueLast(m_Vertices[i0]);
			_rPosConvexPoly.InsertUniqueLast(m_Vertices[i1]);
		}
		// Edge Behind
		else if (VertexClassification[i0] == EClassify_Behind && VertexClassification[i1] == EClassify_Behind)
		{
			_rNegConvexPoly.InsertUniqueLast(m_Vertices[i0]);
			_rNegConvexPoly.InsertUniqueLast(m_Vertices[i1]);
		}
		// Edge Coplanar
		else if (VertexClassification[i0] == EClassify_Coplanar && VertexClassification[i1] == EClassify_Coplanar)
		{
			NFoo::DebugBreak();
		}
		// Edge Cuts
		else
		{
			if (VertexClassification[i1] == EClassify_Coplanar)
			{
				if (VertexClassification[i0] == EClassify_InFront)
				{
					_rPosConvexPoly.InsertUniqueLast(m_Vertices[i0]);
					_rPosConvexPoly.InsertUniqueLast(m_Vertices[i1]);
				}
				else
				{
					_rNegConvexPoly.InsertUniqueLast(m_Vertices[i0]);
					_rNegConvexPoly.InsertUniqueLast(m_Vertices[i1]);
				}
			}
			else if (VertexClassification[i0] == EClassify_Coplanar)
			{
				if (VertexClassification[i1] == EClassify_InFront)
				{
					_rPosConvexPoly.InsertUniqueLast(m_Vertices[i0]);
					_rPosConvexPoly.InsertUniqueLast(m_Vertices[i1]);
				}
				else
				{
					_rNegConvexPoly.InsertUniqueLast(m_Vertices[i0]);
					_rNegConvexPoly.InsertUniqueLast(m_Vertices[i1]);
				}
			}
			else
			{
				Assert(VertexClassification[i0] != VertexClassification[i1]);

				if (VertexClassification[i0] == EClassify_InFront)
					_rPosConvexPoly.InsertUniqueLast(m_Vertices[i0]);
				else
					_rNegConvexPoly.InsertUniqueLast(m_Vertices[i0]);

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

	return true;
}

/*
	if (_Plane.ClassifyTriangle(*this) != EClassify_Cuts)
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
		if (VertexClassification[i0] == EClassify_InFront && VertexClassification[i1] == EClassify_InFront)
		{
			_rPosConvexPoly.InsertLast(m_Vertices[i0]);
		}
		// Edge Behind
		else if (VertexClassification[i0] == EClassify_Behind && VertexClassification[i1] == EClassify_Behind)
		{
			_rNegConvexPoly.InsertLast(m_Vertices[i0]);
		}
		// Edge Coplanar
		else if (VertexClassification[i0] == EClassify_Coplanar && VertexClassification[i1] == EClassify_Coplanar)
		{
			NFoo::DebugBreak();
		}
		// Edge Cuts
		else
		{
			if (VertexClassification[i1] == EClassify_Coplanar)
			{
				if (VertexClassification[i0] == EClassify_InFront)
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
			else if (VertexClassification[i0] == EClassify_Coplanar)
			{
				if (VertexClassification[i1] == EClassify_InFront)
					_rPosConvexPoly.InsertLast(m_Vertices[i0]);
				else
					_rNegConvexPoly.InsertLast(m_Vertices[i0]);
			}
			else
			{
				Assert(VertexClassification[i0] != VertexClassification[i1]);

				if (VertexClassification[i0] == EClassify_InFront)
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
