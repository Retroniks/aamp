// ----------------------------------------------------------------
// File: geometryutil.h
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#ifndef FRAMEWORK_GEOMETRYUTIL
#define FRAMEWORK_GEOMETRYUTIL

#include <framework/base/base.h>
#include <framework/base/array.h>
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

	private:
		static void PolygonAddVertex(TVec3Array &rPolygon, const TVec3 &Vertex, T Epsilon = 1e-8f);
	};

	// ----------------------------------------------------------------
	// Name:		ClipPolygon
	// Description: None
	// ----------------------------------------------------------------
	template <typename T>
	void TGeometryUtil<T>::ClipPolygon(const TVec4 &Plane, const TVec3 *pVertices, int NumVertices, TVec3Array &rPolygonPos, TVec3Array &rPolygonNeg, T Epsilon)
	{
		const int MAX_VERTICES = 10;
		T pVertexDist[MAX_VERTICES];
		TVec3 PlaneNormal(Plane.x, Plane.y, Plane.z);

		FW_ASSERT_MSG(NumVertices < MAX_VERTICES, "Too many vertices in convex polygon input");

		for (int i = 0; i < NumVertices; i++)
			pVertexDist[i] = Dot(Plane, TVec4(pVertices[i]));

		// Clip edges
		for (int i = 0; i < NumVertices; i++)
		{
			int i0 = i;
			int i1 = (i + 1) % NumVertices;

			// Edge In Front
			if (pVertexDist[i0] >= 0 && pVertexDist[i1] >= 0)
			{
				PolygonAddVertex(rPolygonPos, pVertices[i0]);
				PolygonAddVertex(rPolygonPos, pVertices[i1]);
			}
			// Edge Behind
			else if (pVertexDist[i0] < 0 && pVertexDist[i1] < 0)
			{
				PolygonAddVertex(rPolygonNeg, pVertices[i0]);
				PolygonAddVertex(rPolygonNeg, pVertices[i1]);
			}
			// Edge Cuts
			else
			{
				if (pVertexDist[i0] >= 0)
					PolygonAddVertex(rPolygonPos, pVertices[i0]);
				else
					PolygonAddVertex(rPolygonNeg, pVertices[i0]);

				TVec3 Edge = pVertices[i1] - pVertices[i0];
				T a = -Dot(Plane, TVec4(pVertices[i0]));
				T b =  Dot(Plane, TVec4(Edge, 0));
				TVec3 p = pVertices[i0] + Edge * a / b;
				TVec3 e = PlaneNormal*T(0.0001);

				PolygonAddVertex(rPolygonPos, p + e);
				PolygonAddVertex(rPolygonNeg, p - e);
			}
		}

#ifndef CONF_RELEASE
		FW_ASSERT(rPolygonPos.GetSize() == 0 || rPolygonPos.GetSize() > 2);
		FW_ASSERT(rPolygonNeg.GetSize() == 0 || rPolygonNeg.GetSize() > 2);

		for (int i = rPolygonPos.GetSize()-1; i >= 0; i--)
			FW_ASSERT(Dot(Plane, TVec4(rPolygonPos[i])) >= 0);
		for (int i = rPolygonNeg.GetSize()-1; i >= 0; i--)
			FW_ASSERT(Dot(Plane, TVec4(rPolygonNeg[i])) < 0);
#endif
	}

	// ----------------------------------------------------------------
	// Name:		PolygonAddVertex
	// Description: None
	// ----------------------------------------------------------------
	template <typename T>
	void NFramework::TGeometryUtil<T>::PolygonAddVertex(TVec3Array &rPolygon, const TVec3 &Vertex, T Epsilon)
	{
		for (int i = rPolygon.GetSize()-1; i >= 0; i--)
		{
			if (rPolygon[i].GetSquareDistanceTo(Vertex) <= Epsilon)
				return;
		}

		rPolygon.PushBack(Vertex);
	}
}

#endif
