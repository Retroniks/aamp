// ----------------------------------------------------------------
// File: geometryutil.h
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#ifndef FRAMEWORK_INTERSECT
#define FRAMEWORK_INTERSECT

#include <framework/base/base.h>
#include <framework/math/vec3.h>
#include <framework/math/vec4.h>

namespace NFramework
{
	template <typename T>
	class TGeometryUtil
	{
		typedef TVector3<T> TVec3;
		typedef TVector4<T> TVec4;
		typedef TArray<TVec3> TVec3Array;
		typedef TArray<TVec4> TVec4Array;

	public:
		static void ClipPolygon(const TVec4 &Plane, const TVec3 *pVertices, int NumVertices, TVec3Array &rPolygonPos, TVec3Array &rPolygonNeg, T Epsilon = 0);
	};

	// ----------------------------------------------------------------
	// Name:		ClipPolygon
	// Description: None
	// ----------------------------------------------------------------
	template <typename T>
	void TGeometryUtil<T>::ClipPolygon(const TVec4 &Plane, const TVec3 *pVertices, int NumVertices, TVec3Array &rPolygonPos, TVec3Array &rPolygonNeg, T Epsilon /*= 0*/)
	{
		CBSPPlane::EClass PolyClass = Plane.Classify(*this);

		if (PolyClass == CBSPPlane::CLASS_INFRONT)
		{
			rPosConvexPoly.PushBack(m_Vertices[0]);
			rPosConvexPoly.PushBack(m_Vertices[1]);
			rPosConvexPoly.PushBack(m_Vertices[2]);
		}
		else if (PolyClass == CBSPPlane::CLASS_BEHIND)
		{
			rNegConvexPoly.PushBack(m_Vertices[0]);
			rNegConvexPoly.PushBack(m_Vertices[1]);
			rNegConvexPoly.PushBack(m_Vertices[2]);
		}
		else if (PolyClass != CBSPPlane::CLASS_CUTS)
			return;

		SRayIntersection Intersect;
		CBSPPlane::EClass pVertexClass[3];

		for (int i = 0; i < 3; i++)
			pVertexClass[i] = Plane.Classify(m_Vertices[i]);

		// Edges
		for (int i = 0; i < 3; i++)
		{
			int i0 = i;
			int i1 = (i + 1) % 3;

			// Edge In Front
			if (pVertexClass[i0] == CBSPPlane::CLASS_INFRONT && pVertexClass[i1] == CBSPPlane::CLASS_INFRONT)
			{
				InsertUnique(rPosConvexPoly, m_Vertices[i0]);
				InsertUnique(rPosConvexPoly, m_Vertices[i1]);
			}
			// Edge Behind
			else if (pVertexClass[i0] == CBSPPlane::CLASS_BEHIND && pVertexClass[i1] == CBSPPlane::CLASS_BEHIND)
			{
				InsertUnique(rNegConvexPoly, m_Vertices[i0]);
				InsertUnique(rNegConvexPoly, m_Vertices[i1]);
			}
			// Edge Cuts
			else
			{
				FW_ASSERT(pVertexClass[i0] != pVertexClass[i1]);

				if (pVertexClass[i0] == CBSPPlane::CLASS_INFRONT)
					InsertUnique(rPosConvexPoly, m_Vertices[i0]);
				else
					InsertUnique(rNegConvexPoly, m_Vertices[i0]);

				TVector3<T> Edge = m_Vertices[i1] - m_Vertices[i0];
				T a = -Dot(Plane.m_PlaneCoeff, dvec4(m_Vertices[i0], 1.0));
				T b = Dot(Plane.m_PlaneCoeff, dvec4(Edge, 0.0));
				TVector3<T> p = m_Vertices[i0] + Edge * a / b;

				InsertUnique(rPosConvexPoly, p);
				InsertUnique(rNegConvexPoly, p-0.0001*Plane.m_PlaneCoeff.GetVec3());
			}
		}

#ifndef CONF_RELEASE
		for (int i = rPosConvexPoly.GetSize()-1; i >= 0; i--)
			FW_ASSERT(Plane.Classify(rPosConvexPoly[i]) == CBSPPlane::CLASS_INFRONT);
		for (int i = rNegConvexPoly.GetSize()-1; i >= 0; i--)
			FW_ASSERT(Plane.Classify(rNegConvexPoly[i]) == CBSPPlane::CLASS_BEHIND);
#endif
	}
}

#endif
