// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// File: geometryutil.h
//
// Copyright (C) Markus Buretorp
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

#ifndef FRAMEWORK_GEOMETRYUTIL
#define FRAMEWORK_GEOMETRYUTIL

#include <framework/base/array.h>
#include <framework/math/vec2.h>
#include <framework/math/vec3.h>
#include <framework/math/vec4.h>

namespace NFramework
{
	// Constants
	enum
	{
		GEOMUTIL_MAXVERTICES = 32
	};

	void TangentSpace_Compute(int nIndices, int nVertices, const uint16 *pIndices, const vec3 *pPos, const vec2 *pTexCoords, vec3 *pNormals, vec4 *pTangents, int Stride);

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
		// Polygon
		static void Polygon_Clip(const TVec4 &ClipPlane, const TVec3 *pPos, int nVertices, TVec3Array &rPolygonPos, TVec3Array &rPolygonNeg, T Epsilon = 1e-8);
		static vec3 Polygon_ComputeNormal(const TVec3 &v0, const TVec3 &v1, const TVec3 &v2);

		// Tangent-Space
		static void TangentSpace_Compute(int nIndices, int nVertices, const uint16 *pIndices, const vec3 *pPos, const vec2 *pTexCoords, vec3 *pNormals, vec4 *pTangents, int Stride);

	private:
		static void Polygon_AddVertex(TVec3Array &rPolygon, const TVec3 &Vertex);
		friend void TangentSpace_Compute(int nIndices, int nVertices, const uint16 *pIndices, const vec3 *pPos, const vec2 *pTexCoords, vec3 *pNormals, vec4 *pTangents, int Stride);
	};

	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	// Function:	TangentSpace_Compute
	// Description: N/A
	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	template <typename T>
	void NFramework::TGeometryUtil<T>::TangentSpace_Compute(int nIndices, int nVertices, const uint16 *pIndices, const vec3 *pPos, const vec2 *pTexCoords, vec3 *pNormals, vec4 *pTangents, int Stride)
	{
		NFramework::TangentSpace_Compute(nIndices, nVertices, pIndices, pPos, pTexCoords, pNormals, pTangents, Stride);
	}

	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	// Function:	Polygon_ComputeNormal
	// Description: N/A
	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	template <typename T>
	vec3 NFramework::TGeometryUtil<T>::Polygon_ComputeNormal(const TVec3 &v0, const TVec3 &v1, const TVec3 &v2)
	{
		TVec3 c = Cross(v1 - v0, v2 - v0);

		if (c.x == 0 && c.y == 0 && c.z == 0)
		{
			F_TRACE("Error: Zero-length face normal detected\n");
			return c;
		}

		return Normalize(c);
	}

	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	// Function:	Polygon_Clip
	// Description: N/A
	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	template <typename T>
	void TGeometryUtil<T>::Polygon_Clip(const TVec4 &ClipPlane, const TVec3 *pPos, int nVertices, TVec3Array &rPolygonPos, TVec3Array &rPolygonNeg, T Epsilon)
	{
		F_ASSERT2(nVertices > 2 && nVertices < GEOMUTIL_MAXVERTICES, "Too few/many vertices in convex polygon input");

		rPolygonPos.Clear();
		rPolygonNeg.Clear();

		T pVertexDist[GEOMUTIL_MAXVERTICES];
		TVec3 ClipPlaneNormal(ClipPlane.x, ClipPlane.y, ClipPlane.z);
		TVec3 EpsilonClip = ClipPlaneNormal * Epsilon;

		for (int i = 0; i < nVertices; i++)
			pVertexDist[i] = Dot(ClipPlane, TVec4(pPos[i]));

		// Clip edges
		for (int i = 0; i < nVertices; i++)
		{
			int i0 = i;
			int i1 = (i + 1) % nVertices;

			// Edge In Front
			if (pVertexDist[i0] >= 0 && pVertexDist[i1] >= 0)
			{
				Polygon_AddVertex(rPolygonPos, pPos[i0]);
				Polygon_AddVertex(rPolygonPos, pPos[i1]);
			}
			// Edge Behind
			else if (pVertexDist[i0] < 0 && pVertexDist[i1] < 0)
			{
				Polygon_AddVertex(rPolygonNeg, pPos[i0]);
				Polygon_AddVertex(rPolygonNeg, pPos[i1]);
			}
			// Edge Cuts
			else
			{
				if (pVertexDist[i0] >= 0)
					Polygon_AddVertex(rPolygonPos, pPos[i0]);
				else
					Polygon_AddVertex(rPolygonNeg, pPos[i0]);

				TVec3 Edge = pPos[i1] - pPos[i0];
				T Numerator = -Dot(ClipPlane, TVec4(pPos[i0]));
				T Denominator =  Dot(ClipPlane, TVec4(Edge, 0));
				TVec3 p = pPos[i0] + Edge * Numerator / Denominator;

				Polygon_AddVertex(rPolygonPos, p + EpsilonClip);
				Polygon_AddVertex(rPolygonNeg, p - EpsilonClip);
			}
		}

		//if (rPolygonPos.GetSize() < 3)
		//	rPolygonPos.Clear();
		//if (rPolygonNeg.GetSize() < 3)
		//	rPolygonNeg.Clear();

#ifndef F_CONF_RELEASE
//		F_ASSERT(rPolygonPos.GetSize() == 0 || rPolygonPos.GetSize() > 2);
//		F_ASSERT(rPolygonNeg.GetSize() == 0 || rPolygonNeg.GetSize() > 2);

		for (int i = rPolygonPos.GetSize(); i--;)
			F_ASSERT(Dot(ClipPlane, TVec4(rPolygonPos[i])) >= 0);
		for (int i = rPolygonNeg.GetSize(); i--;)
			F_ASSERT(Dot(ClipPlane, TVec4(rPolygonNeg[i])) < 0);
#endif
	}

	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	// Function:	Polygon_AddVertex
	// Description: N/A
	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	template <typename T>
	void NFramework::TGeometryUtil<T>::Polygon_AddVertex(TVec3Array &rPolygon, const TVec3 &Vertex)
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
