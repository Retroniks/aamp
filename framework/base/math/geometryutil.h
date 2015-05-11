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
	typedef FPlane<T> LPlane;
	typedef FVector3<T> LVec3;
	typedef FVector4<T> LVec4;
	typedef FArray<LVec3> LVec3Array;
	typedef FArray<LVec4> LVec4Array;

public:
	// Clip a convex polygon against a plane and returns the polygon in front and behind of it
	static void PolygonClip(const LPlane& ClipPlane, const LVec3* pVertices, int nVertices, LVec3Array*, LVec3Array*, T Epsilon = 1e-8);
	// Returns the normal of the plane defined by three points
	static LVec3 PolygonNormal(const LVec3& v0, const LVec3& v1, const LVec3& v2);

private:
	static void AddPolygonVertex(LVec3Array* pWinding, const LVec3& Vertex);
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
void FGeometryUtil<T>::PolygonClip(const LPlane& ClipPlane, const LVec3* pVertices, int nVertices, LVec3Array* pPositiveWinding, LVec3Array* pNegativeWinding, T Epsilon)
{
	F_ASSERT2(nVertices > 2, "Too few vertices in convex polygon");

	const LVec4& ClipPlaneCoff = ClipPlane.GetCoefficients();
	const LVec3 EpsilonClip = ClipPlane.GetNormal() * Epsilon;

	if (pPositiveWinding)
		pPositiveWinding->Clear();
	if (pNegativeWinding)
		pNegativeWinding->Clear();

	FArrayInplacePOD<T, 32, true> VertexDistances;
	VertexDistances.SetLength(nVertices);

	for (int i = 0; i < nVertices; i++)
		VertexDistances[i] = LVec4::Dot4(ClipPlaneCoff, LVec4(pVertices[i]));

	// Clip edges
	for (int i = 0; i < nVertices; i++)
	{
		const int i0 = i;
		const int i1 = (i + 1) % nVertices;

		// Edge In Front
		if (VertexDistances[i0] >= 0 && VertexDistances[i1] >= 0)
		{
			AddPolygonVertex(pPositiveWinding, pVertices[i0]);
			AddPolygonVertex(pPositiveWinding, pVertices[i1]);
		}
		// Edge Behind
		else if (VertexDistances[i0] < 0 && VertexDistances[i1] < 0)
		{
			AddPolygonVertex(pNegativeWinding, pVertices[i0]);
			AddPolygonVertex(pNegativeWinding, pVertices[i1]);
		}
		// Edge Cuts
		else
		{
			if (VertexDistances[i0] >= 0)
				AddPolygonVertex(pPositiveWinding, pVertices[i0]);
			else
				AddPolygonVertex(pNegativeWinding, pVertices[i0]);

			const LVec3 Edge = pVertices[i1] - pVertices[i0];
			const T Numerator = -LVec4::Dot4(ClipPlaneCoff, LVec4(pVertices[i0]));
			const T Denominator =  LVec4::Dot4(ClipPlaneCoff, LVec4(Edge, 0));
			const LVec3 p = pVertices[i0] + Edge * Numerator / Denominator;

			AddPolygonVertex(pPositiveWinding, p + EpsilonClip);
			AddPolygonVertex(pNegativeWinding, p - EpsilonClip);
		}
	}

	//if (pPositiveWinding.GetLength() < 3)
	//	pPositiveWinding.Invalidate();
	//if (pNegativeWinding.GetLength() < 3)
	//	pNegativeWinding.Invalidate();

#ifdef F_ENABLE_ASSERT
	if (pPositiveWinding)
	{
//		F_ASSERT(pPositiveWinding.GetLength() == 0 || pPositiveWinding.GetLength() > 2);
		for (int i = pPositiveWinding->GetLength(); i--;)
			F_ASSERT(LVec4::Dot4(ClipPlaneCoff, LVec4((*pPositiveWinding)[i])) >= 0);
	}
	if (pNegativeWinding)
	{
//		F_ASSERT(pNegativeWinding.GetLength() == 0 || pNegativeWinding.GetLength() > 2);
		for (int i = pNegativeWinding->GetLength(); i--;)
			F_ASSERT(LVec4::Dot4(ClipPlaneCoff, LVec4((*pNegativeWinding)[i])) < 0);
	}
#endif
}

// ----------------------------------------------------------------
// Function:	AddPolygonVertex
// Description: N/A
// ----------------------------------------------------------------
template <typename T>
void FGeometryUtil<T>::AddPolygonVertex(LVec3Array* pWinding, const LVec3& Vertex)
{
	if (pWinding)
	{
		if (pWinding->GetLength() == 0 || pWinding->GetLast() != Vertex)
			pWinding->PushBack(Vertex);
	}
}
