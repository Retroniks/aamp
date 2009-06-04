// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// File: geometryutil.h
//
// Copyright (C) Markus Buretorp
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

#ifndef FRAMEWORK_GEOMETRYUTIL
#define FRAMEWORK_GEOMETRYUTIL

#include <framework/base/base.h>
#include <framework/base/array.h>
#include <framework/math/vec3.h>
#include <framework/math/vec4.h>

namespace NFramework
{
	// Constants
	enum
	{
		GEOMUTIL_MAXVERTICES = 32
	};

	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	// Class:		TGeometryUtil
	// Description: N/A
	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	template <typename T>
	class TGeometryUtil
	{
		typedef TVector3<T> TVec3;
		typedef TVector4<T> TVec4;
		typedef TArray<TVec3> TVec3Array;
		typedef TArray<TVec4> TVec4Array;

	public:
		static void ClipPolygon(const TVec4 &ClipPlane, const TVec3 *pVertices, int nVertices, TVec3Array &rPolygonPos, TVec3Array &rPolygonNeg, T Epsilon = 1e-8);

	private:
		static void PolygonAddVertex(TVec3Array &rPolygon, const TVec3 &Vertex);
	};

	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	// Function:	ClipPolygon
	// Description: N/A
	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	template <typename T>
	void TGeometryUtil<T>::ClipPolygon(const TVec4 &ClipPlane, const TVec3 *pVertices, int nVertices, TVec3Array &rPolygonPos, TVec3Array &rPolygonNeg, T Epsilon)
	{
		F_ASSERT2(nVertices > 2 && nVertices < GEOMUTIL_MAXVERTICES, "Too few/many vertices in convex polygon input");

		T pVertexDist[GEOMUTIL_MAXVERTICES];
		TVec3 ClipPlaneNormal(ClipPlane.x, ClipPlane.y, ClipPlane.z);
		TVec3 EpsilonClip = ClipPlaneNormal * Epsilon;

		for (int i = 0; i < nVertices; i++)
			pVertexDist[i] = Dot(ClipPlane, TVec4(pVertices[i]));

		// Clip edges
		for (int i = 0; i < nVertices; i++)
		{
			int i0 = i;
			int i1 = (i + 1) % nVertices;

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
				T Numerator = -Dot(ClipPlane, TVec4(pVertices[i0]));
				T Denominator =  Dot(ClipPlane, TVec4(Edge, 0));
				TVec3 p = pVertices[i0] + Edge * Numerator / Denominator;

				PolygonAddVertex(rPolygonPos, p + EpsilonClip);
				PolygonAddVertex(rPolygonNeg, p - EpsilonClip);
			}
		}

		//if (rPolygonPos.GetSize() < 3)
		//	rPolygonPos.Clear();
		//if (rPolygonNeg.GetSize() < 3)
		//	rPolygonNeg.Clear();

#ifndef D_CONF_RELEASE
		F_ASSERT(rPolygonPos.GetSize() == 0 || rPolygonPos.GetSize() > 2);
		F_ASSERT(rPolygonNeg.GetSize() == 0 || rPolygonNeg.GetSize() > 2);

		for (int i = rPolygonPos.GetSize(); i--;)
			F_ASSERT(Dot(ClipPlane, TVec4(rPolygonPos[i])) >= 0);
		for (int i = rPolygonNeg.GetSize(); i--;)
			F_ASSERT(Dot(ClipPlane, TVec4(rPolygonNeg[i])) < 0);
#endif
	}

	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	// Function:	PolygonAddVertex
	// Description: N/A
	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	template <typename T>
	void NFramework::TGeometryUtil<T>::PolygonAddVertex(TVec3Array &rPolygon, const TVec3 &Vertex)
	{
		for (int i = rPolygon.GetSize(); i--;)
		{
			if (rPolygon[i] == Vertex)
				return;
		}

		rPolygon.PushBack(Vertex);
	}
}

#endif
