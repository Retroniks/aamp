// ----------------------------------------------------------------
// File: convexpolygon.cpp
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#include <framework/base/system.h>
#include <framework/base/fixedarray.h>
#include "convexpolygon.h"
#include "ray.h"

using namespace NFramework;

// ----------------------------------------------------------------
// Name:		None
// Description: None
// ----------------------------------------------------------------
CConvexPolygon::CConvexPolygon(const vec3 &a, const vec3 &b, const vec3 &c)
{
	m_Vertices.InsertLast(a);
	m_Vertices.InsertLast(b);
	m_Vertices.InsertLast(c);
}

// ----------------------------------------------------------------
// Name:		None
// Description: None
// ----------------------------------------------------------------
CConvexPolygon::CConvexPolygon(const vec3 &a, const vec3 &b, const vec3 &c, const vec3 &d)
{
	m_Vertices.InsertLast(a);
	m_Vertices.InsertLast(b);
	m_Vertices.InsertLast(c);
	m_Vertices.InsertLast(d);
}

// ----------------------------------------------------------------
// Name:		Clip
// Description: None
// ----------------------------------------------------------------
bool CConvexPolygon::Clip(const CPlane &Plane)
{
	if (m_Vertices.IsEmpty())
		return false;

	int Classification = Plane.ClassifyConvexPolygon(*this);

	if (Classification == CPlane::CLASSIFY_BEHIND)
	{
		m_Vertices.Clear();
		return true;
	}
	else if (Classification != CPlane::CLASSIFY_CUTS)
		return false;

	TFixedArray<int> VertexClassification(m_Vertices.GetSize());
	TArray<vec3> NewVertices;
	vec3 IntersectionPoint;

	for (int i = 0; i < m_Vertices.GetSize(); i++)
		VertexClassification[i] = Plane.ClassifyPoint(m_Vertices[i]);

	// Edges
	for (int i = 0; i < m_Vertices.GetSize(); i++)
	{
		int i0 = i;
		int i1 = (i + 1) % m_Vertices.GetSize();

		// Edge In Front
		if (VertexClassification[i0] == CPlane::CLASSIFY_INFRONT && VertexClassification[i1] == CPlane::CLASSIFY_INFRONT)
		{
			InsertUnique(NewVertices, m_Vertices[i0]);
			InsertUnique(NewVertices, m_Vertices[i1]);
		}
		// Edge Behind
		else if (VertexClassification[i0] == CPlane::CLASSIFY_BEHIND && VertexClassification[i1] == CPlane::CLASSIFY_BEHIND)
		{
		}
		// Edge Coplanar
		else if (VertexClassification[i0] == CPlane::CLASSIFY_COPLANAR && VertexClassification[i1] == CPlane::CLASSIFY_COPLANAR)
		{
			InsertUnique(NewVertices, m_Vertices[i0]);
			InsertUnique(NewVertices, m_Vertices[i1]);
		}
		// Edge Cuts
		else
		{
			// In
			if (VertexClassification[i0] == CPlane::CLASSIFY_INFRONT)
			{
				InsertUnique(NewVertices, m_Vertices[i0]);

				if (VertexClassification[i1] == CPlane::CLASSIFY_COPLANAR)
				{
					InsertUnique(NewVertices, m_Vertices[i1]);
				}
				else
				{
					if (Plane.RayIntersection(CRay(m_Vertices[i0], m_Vertices[i1]), IntersectionPoint))
						InsertUnique(NewVertices, IntersectionPoint);
					else
						DebugBreak();
				}
			}
			// Out
			else 
			{
				if (VertexClassification[i0] == CPlane::CLASSIFY_COPLANAR)
				{
					InsertUnique(NewVertices, m_Vertices[i0]);
				}
				else
				{
					if (Plane.RayIntersection(CRay(m_Vertices[i0], m_Vertices[i1]), IntersectionPoint))
						InsertUnique(NewVertices, IntersectionPoint);
					else
						DebugBreak();
				}

				InsertUnique(NewVertices, m_Vertices[i1]);
			}
		}
	}

	m_Vertices = NewVertices;

	return true;
}

// ----------------------------------------------------------------
// Name:		Split
// Description: None
// ----------------------------------------------------------------
bool CConvexPolygon::Split(const CPlane &Plane, CConvexPolygon &rPosPolygon, CConvexPolygon &rNegPolygon)
{
	if (m_Vertices.IsEmpty())
		return false;

	if (Plane.ClassifyConvexPolygon(*this) != CPlane::CLASSIFY_CUTS)
		return false;

	TFixedArray<int8> VertexClassification(m_Vertices.GetSize());

	for (int i = 0; i < m_Vertices.GetSize(); i++)
		VertexClassification[i] = Plane.ClassifyPoint(m_Vertices[i]);

	vec3 IntersectionPoint;

	// Edges
	for (int i = 0; i < m_Vertices.GetSize(); i++)
	{
		int i0 = i;
		int i1 = (i + 1) % m_Vertices.GetSize();

		// Edge In Front
		if (VertexClassification[i0] == CPlane::CLASSIFY_INFRONT && VertexClassification[i1] == CPlane::CLASSIFY_INFRONT)
		{
			InsertUnique(rPosPolygon.m_Vertices, m_Vertices[i0]);
			InsertUnique(rPosPolygon.m_Vertices, m_Vertices[i1]);
		}
		// Edge Behind
		else if (VertexClassification[i0] == CPlane::CLASSIFY_BEHIND && VertexClassification[i1] == CPlane::CLASSIFY_BEHIND)
		{
			InsertUnique(rNegPolygon.m_Vertices, m_Vertices[i0]);
			InsertUnique(rNegPolygon.m_Vertices, m_Vertices[i1]);
		}
		// Edge Coplanar
		else if (VertexClassification[i0] == CPlane::CLASSIFY_COPLANAR && VertexClassification[i1] == CPlane::CLASSIFY_COPLANAR)
		{
			DebugBreak();
		}
		// Edge Cuts
		else
		{
			if (VertexClassification[i1] == CPlane::CLASSIFY_COPLANAR)
			{
				if (VertexClassification[i0] == CPlane::CLASSIFY_INFRONT)
				{
					InsertUnique(rPosPolygon.m_Vertices, m_Vertices[i0]);
					InsertUnique(rPosPolygon.m_Vertices, m_Vertices[i1]);
				}
				else
				{
					InsertUnique(rNegPolygon.m_Vertices, m_Vertices[i0]);
					InsertUnique(rNegPolygon.m_Vertices, m_Vertices[i1]);
				}
			}
			else if (VertexClassification[i0] == CPlane::CLASSIFY_COPLANAR)
			{
				if (VertexClassification[i1] == CPlane::CLASSIFY_INFRONT)
				{
					InsertUnique(rPosPolygon.m_Vertices, m_Vertices[i0]);
					InsertUnique(rPosPolygon.m_Vertices, m_Vertices[i1]);
				}
				else
				{
					InsertUnique(rNegPolygon.m_Vertices, m_Vertices[i0]);
					InsertUnique(rNegPolygon.m_Vertices, m_Vertices[i1]);
				}
			}
			else
			{
				Assert(VertexClassification[i0] != VertexClassification[i1]);

				if (VertexClassification[i0] == CPlane::CLASSIFY_INFRONT)
					InsertUnique(rPosPolygon.m_Vertices, m_Vertices[i0]);
				else
					InsertUnique(rNegPolygon.m_Vertices, m_Vertices[i0]);

				if (Plane.RayIntersection(CRay(m_Vertices[i0], m_Vertices[i1]), IntersectionPoint))
				{
					rPosPolygon.m_Vertices.InsertLast(IntersectionPoint);
					rNegPolygon.m_Vertices.InsertLast(IntersectionPoint);
				}
				else
					DebugBreak();
			}
		}
	}

	return true;
}

// ----------------------------------------------------------------
// Name:		InsertUnique
// Description: None
// ----------------------------------------------------------------
bool CConvexPolygon::InsertUnique(TArray<vec3> &v, const vec3& e) const
{
	if (v.Find(e) != -1)
		return false;

	v.InsertLast(e);
	return true;
}
