// ----------------------------------------------------------------
// File: triangle.h
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#pragma once

// TODO: This is old stuff not currently being used anywhere / 2013-08-31

#if 0

#include <framework/base/containers/array.h>
#include "plane.h"

// ----------------------------------------------------------------
// Class:		FTriangle
// Description: N/A
// ----------------------------------------------------------------
class FTriangle
{
public:
	FTriangle() { }
	FTriangle(const vec3& v0, const vec3& v1, const vec3& v2);

	void			Rebuild();
	void			Split(const FPlane& Plane, FArray<vec3> &rPosConvexPoly, FArray<vec3> &rNegConvexPoly) const;

	bool			OverlapsPoint(const vec3& Point) const;
	bool			OverlapsRay(const class FLineSegment& Ray) const;
	bool			OverlapsRay(const class FLineSegment& Ray, vec3& rIntersectionPoint) const;
	bool			OverlapsSphere(const class FSphere& Sphere) const;

	void			SetVertex(int i, const vec3& v)				{ m_Vertices[i] = v; }
	const vec3&		GetVertex(int i)					const	{ return m_Vertices[i]; }
	const vec3&		GetEdgeNormal(int i)				const	{ return m_EdgeNormals[i]; }
	const FPlane&	GetPlane()							const	{ return m_Plane; }

private:
	bool			InsertUnique(FArray<vec3> &v, const vec3& e) const;
	bool			EdgesOverlapsSphere(const class FSphere& _Sphere) const;

	vec3			m_Vertices[3];
	vec3			m_EdgeNormals[3];
	FPlane			m_Plane;
};

#endif