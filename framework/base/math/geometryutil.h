// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// File: geometryutil.h
//
// Copyright (C) Markus Buretorp
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

#pragma once

#include <framework/base/adt/array.h>
#include <framework/base/math/vec2.h>
#include <framework/base/math/vec3.h>
#include <framework/base/math/vec4.h>

void TangentSpace_Compute_fp32(int nIndices, int nVertices, const uint16* pIndices, const vec3* pPos, const vec2* pTexCoords, vec3* pNormals, vec4* pTangents, int Stride);

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Class:		FGeometryUtil
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
template <typename T>
class FGeometryUtil
{
	typedef FVector3<T> LVec3;
	typedef FVector4<T> LVec4;
	typedef FArray<LVec3> LVec3Array;
	typedef FArray<LVec4> LVec4Array;

	enum
	{
		CLIP_MAXVERTICES = 32
	};

public:
	// Polygon
	static void Polygon_Clip(const LVec4& ClipPlane, const LVec3* pPos, int nVertices, LVec3Array& rPolygonPos, LVec3Array& rPolygonNeg, T Epsilon = 1e-8);
	static vec3 Polygon_ComputeNormal(const LVec3& v0, const LVec3& v1, const LVec3& v2);

	// Tangent-Space
	static void TangentSpace_Compute(int nIndices, int nVertices, const uint16* pIndices, const vec3* pPos, const vec2* pTexCoords, vec3* pNormals, vec4* pTangents, int Stride);

private:
	static void Polygon_AddVertex(LVec3Array& rPolygon, const LVec3& Vertex);
	friend void TangentSpace_Compute_fp32(int nIndices, int nVertices, const uint16* pIndices, const vec3* pPos, const vec2* pTexCoords, vec3* pNormals, vec4* pTangents, int Stride);
};

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	TangentSpace_Compute
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
template <typename T>
void FGeometryUtil<T>::TangentSpace_Compute(int nIndices, int nVertices, const uint16* pIndices, const vec3* pPos, const vec2* pTexCoords, vec3* pNormals, vec4* pTangents, int Stride)
{
	TangentSpace_Compute_fp32(nIndices, nVertices, pIndices, pPos, pTexCoords, pNormals, pTangents, Stride);
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	Polygon_ComputeNormal
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
template <typename T>
vec3 FGeometryUtil<T>::Polygon_ComputeNormal(const LVec3& v0, const LVec3& v1, const LVec3& v2)
{
	LVec3 c = Cross(v1 - v0, v2 - v0);

	if (c.x == 0 && c.y == 0 && c.z == 0)
	{
		FTraceMessage("[GeometryUtil] Zero-length face normal detected\n");
		return c;
	}

	return Normalize(c);
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	Polygon_Clip
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
template <typename T>
void FGeometryUtil<T>::Polygon_Clip(const LVec4& ClipPlane, const LVec3* pPos, int nVertices, LVec3Array& rPolygonPos, LVec3Array& rPolygonNeg, T Epsilon)
{
	F_ASSERT2(nVertices > 2 && nVertices < CLIP_MAXVERTICES, "Too few/many vertices in convex polygon input");

	rPolygonPos.Clear();
	rPolygonNeg.Clear();

	T pVertexDist[CLIP_MAXVERTICES];
	LVec3 ClipPlaneNormal(ClipPlane.x, ClipPlane.y, ClipPlane.z);
	LVec3 EpsilonClip = ClipPlaneNormal * Epsilon;

	for (int i = 0; i < nVertices; i++)
		pVertexDist[i] = Dot(ClipPlane, LVec4(pPos[i]));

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

			LVec3 Edge = pPos[i1] - pPos[i0];
			T Numerator = -Dot(ClipPlane, LVec4(pPos[i0]));
			T Denominator =  Dot(ClipPlane, LVec4(Edge, 0));
			LVec3 p = pPos[i0] + Edge * Numerator / Denominator;

			Polygon_AddVertex(rPolygonPos, p + EpsilonClip);
			Polygon_AddVertex(rPolygonNeg, p - EpsilonClip);
		}
	}

	//if (rPolygonPos.GetLength() < 3)
	//	rPolygonPos.Clear();
	//if (rPolygonNeg.GetLength() < 3)
	//	rPolygonNeg.Clear();

#ifndef F_CONFIG_RELEASE
//		F_ASSERT(rPolygonPos.GetLength() == 0 || rPolygonPos.GetLength() > 2);
//		F_ASSERT(rPolygonNeg.GetLength() == 0 || rPolygonNeg.GetLength() > 2);

	for (int i = rPolygonPos.GetLength(); i--;)
		F_ASSERT(Dot(ClipPlane, LVec4(rPolygonPos[i])) >= 0);
	for (int i = rPolygonNeg.GetLength(); i--;)
		F_ASSERT(Dot(ClipPlane, LVec4(rPolygonNeg[i])) < 0);
#endif
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	Polygon_AddVertex
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
template <typename T>
void FGeometryUtil<T>::Polygon_AddVertex(LVec3Array& rPolygon, const LVec3& Vertex)
{
	for (int i = rPolygon.GetLength(); i--;)
	{
		if (rPolygon[i] == Vertex)
			return;
	}

	rPolygon.PushBack(Vertex);
}
