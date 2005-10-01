// ----------------------------------------------------------------
// File: triangle.h
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#ifndef _MATH_TRIANGLE_
#define _MATH_TRIANGLE_

#include <framework/func/vector.h>
#include "plane.h"

namespace NMath
{
	using namespace NFramework;

	//
	// Triangle
	//
	class CTriangle
	{
	public:
		CTriangle() { }
		CTriangle(const vec3 &_v0, const vec3 &_v1, const vec3 &_v2);

		void			Rebuild();
		bool			Split(const CPlane &_Plane, TVector<vec3> &_rPosConvexPoly, TVector<vec3> &_rNegConvexPoly) const;

		// Overlapping tests
		bool			OverlapsPoint(const vec3 &_Point) const;
		bool			OverlapsRay(const class CRay &_Ray) const;
		bool			OverlapsRay(const class CRay &_Ray, vec3 &_rIntersectionPoint) const;
		bool			OverlapsSphere(const class CSphere &_Sphere) const;

		void			SetVertex(int i, const vec3 &_V)			{ m_Vertices[i] = _V; }
		const vec3&		GetVertex(int i)						const	{ return m_Vertices[i]; }
		const vec3&		EdgeNormal(int i)					const	{ return m_EdgeNormals[i]; }
		const CPlane&	Plane()								const	{ return m_Plane; }	

		mutable int8	m_Tag;

	private:
		bool			EdgesOverlapsSphere(const class CSphere &_Sphere) const;

		vec3			m_Vertices[3];
		vec3			m_EdgeNormals[3];
		CPlane			m_Plane;
	};

}

#endif
