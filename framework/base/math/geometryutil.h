// ----------------------------------------------------------------
// File: geometryutil.h
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#pragma once

#include <framework/base/container/array.h>
#include <framework/base/math/vec2.h>
#include <framework/base/math/vec3.h>
#include <framework/base/math/vec4.h>
#include <framework/base/math/plane.h>

// ----------------------------------------------------------------
// Class:		FGeometryUtil
// Description: N/A
// ----------------------------------------------------------------
template <typename T>
class FGeometryUtil
{
	typedef FVector3<T> LVec3;
	typedef FVector4<T> LVec4;
	typedef FArray<LVec3> LVec3Array;
	typedef FArray<LVec4> LVec4Array;
	typedef FPlane<T> LPlane;

	enum
	{
		CLIP_MAXVERTICES = 32
	};

public:
	// Clip a convex polygon against a plane and returns the polygon in front and behind of it
	static void PolygonClip(const LPlane& ClipPlane, const LVec3* pVertices, int nVertices, LVec3Array& rPolygonPos, LVec3Array& rPolygonNeg, T Epsilon = 1e-8);
	// Returns the normal of the plane defined by three points
	static LVec3 PolygonNormal(const LVec3& v0, const LVec3& v1, const LVec3& v2);

private:
	static void AddPolygonVertex(LVec3Array& rPolygon, const LVec3& Vertex);
};

// ----------------------------------------------------------------
// Function:	PolygonNormal
// Description: N/A
// ----------------------------------------------------------------
template <typename T>
FVector3<T> FGeometryUtil<T>::PolygonNormal(const LVec3& v0, const LVec3& v1, const LVec3& v2)
{
	const LVec3 c = LVec3::Cross(v1 - v0, v2 - v0);

	if (c.x == 0 && c.y == 0 && c.z == 0)
	{
		FLog::Print("[GeometryUtil] Zero-length face normal detected\n");
		return c;
	}

	return LVec3::Normalize(c);
}

// ----------------------------------------------------------------
// Function:	PolygonClip
// Description: N/A
// ----------------------------------------------------------------
template <typename T>
void FGeometryUtil<T>::PolygonClip(const LPlane& ClipPlane, const LVec3* pVertices, int nVertices, LVec3Array& rPolygonPos, LVec3Array& rPolygonNeg, T Epsilon)
{
	F_ASSERT2(nVertices > 2 && nVertices < CLIP_MAXVERTICES, "Too few/many vertices in convex polygon input");

	const LVec4& ClipPlaneCoff = ClipPlane.GetCoefficients();

	rPolygonPos.Clear();
	rPolygonNeg.Clear();

	T pVertexDist[CLIP_MAXVERTICES];
	LVec3 ClipPlaneNormal(ClipPlaneCoff.x, ClipPlaneCoff.y, ClipPlaneCoff.z);
	LVec3 EpsilonClip = ClipPlaneNormal * Epsilon;

	for (int i = 0; i < nVertices; i++)
		pVertexDist[i] = LVec4::Dot4(ClipPlaneCoff, LVec4(pVertices[i]));

	// Clip edges
	for (int i = 0; i < nVertices; i++)
	{
		const int i0 = i;
		const int i1 = (i + 1) % nVertices;

		// Edge In Front
		if (pVertexDist[i0] >= 0 && pVertexDist[i1] >= 0)
		{
			AddPolygonVertex(rPolygonPos, pVertices[i0]);
			AddPolygonVertex(rPolygonPos, pVertices[i1]);
		}
		// Edge Behind
		else if (pVertexDist[i0] < 0 && pVertexDist[i1] < 0)
		{
			AddPolygonVertex(rPolygonNeg, pVertices[i0]);
			AddPolygonVertex(rPolygonNeg, pVertices[i1]);
		}
		// Edge Cuts
		else
		{
			if (pVertexDist[i0] >= 0)
				AddPolygonVertex(rPolygonPos, pVertices[i0]);
			else
				AddPolygonVertex(rPolygonNeg, pVertices[i0]);

			const LVec3 Edge = pVertices[i1] - pVertices[i0];
			const T Numerator = -LVec4::Dot4(ClipPlaneCoff, LVec4(pVertices[i0]));
			const T Denominator =  LVec4::Dot4(ClipPlaneCoff, LVec4(Edge, 0));
			const LVec3 p = pVertices[i0] + Edge * Numerator / Denominator;

			AddPolygonVertex(rPolygonPos, p + EpsilonClip);
			AddPolygonVertex(rPolygonNeg, p - EpsilonClip);
		}
	}

	//if (rPolygonPos.GetLength() < 3)
	//	rPolygonPos.Invalidate();
	//if (rPolygonNeg.GetLength() < 3)
	//	rPolygonNeg.Invalidate();

#ifdef F_ENABLE_ASSERT
//		F_ASSERT(rPolygonPos.GetLength() == 0 || rPolygonPos.GetLength() > 2);
//		F_ASSERT(rPolygonNeg.GetLength() == 0 || rPolygonNeg.GetLength() > 2);

	for (int i = rPolygonPos.GetLength(); i--;)
		F_ASSERT(LVec4::Dot4(ClipPlaneCoff, LVec4(rPolygonPos[i])) >= 0);
	for (int i = rPolygonNeg.GetLength(); i--;)
		F_ASSERT(LVec4::Dot4(ClipPlaneCoff, LVec4(rPolygonNeg[i])) < 0);
#endif
}

// ----------------------------------------------------------------
// Function:	AddPolygonVertex
// Description: N/A
// ----------------------------------------------------------------
template <typename T>
void FGeometryUtil<T>::AddPolygonVertex(LVec3Array& rPolygon, const LVec3& Vertex)
{
	for (int i = rPolygon.GetLength(); i--;)
	{
		if (rPolygon[i] == Vertex)
			return;
	}

	rPolygon.PushBack(Vertex);
}
