// ----------------------------------------------------------------
// File: triangle.h
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#ifndef FRAMEWORK_MATH_TRIANGLE
#define FRAMEWORK_MATH_TRIANGLE

#include <framework/func/vector.h>
#include "plane.h"

namespace NFramework
{
	using namespace NFramework;

	//
	// Triangle
	//
	class CTriangle
	{
	public:
		CTriangle() { }
		CTriangle(const vec3 &v0, const vec3 &v1, const vec3 &v2);

		void			Rebuild();
		bool			Split(const CPlane &Plane, TVector<vec3> &rPosConvexPoly, TVector<vec3> &rNegConvexPoly) const;

		// Overlapping tests
		bool			OverlapsPoint(const vec3 &Point) const;
		bool			OverlapsRay(const class CRay &Ray) const;
		bool			OverlapsRay(const class CRay &Ray, vec3 &rIntersectionPoint) const;
		bool			OverlapsSphere(const class CSphere &Sphere) const;

		void			SetVertex(int i, const vec3 &v)				{ m_Vertices[i] = v; }
		const vec3&		GetVertex(int i)					const	{ return m_Vertices[i]; }
		const vec3&		GetEdgeNormal(int i)				const	{ return m_EdgeNormals[i]; }
		const CPlane&	GetPlane()							const	{ return m_Plane; }	

		mutable int8	m_Tag;

	private:
		bool			EdgesOverlapsSphere(const class CSphere &_Sphere) const;

		vec3			m_Vertices[3];
		vec3			m_EdgeNormals[3];
		CPlane			m_Plane;
	};

}

#endif
