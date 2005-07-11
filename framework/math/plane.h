// ----------------------------------------------------------------
// File: plane.h
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#ifndef _MATH_PLANE_
#define _MATH_PLANE_

#include "vector3.h"

namespace NMath
{

	enum
	{
		EClassify_Coplanar,
		EClassify_InFront,
		EClassify_Behind,
		EClassify_Inside,
		EClassify_Outside,
		EClassify_Cuts
	};

	//
	// Plane
	//
	class CPlane
	{
	public:
		CPlane() { }
		CPlane(const vec3 &_Origin, const vec3 &_Normal);
		CPlane(const vec3 &_v0, const vec3 &_v1, const vec3 &_v2);

		void			Flip();

		int				ClassifyPoint(const vec3 &_Point) const;
		int				ClassifyTriangle(const class CTriangle &_Triangle) const;
		int				ClassifyConvexPolygon(const class CConvexPolygon &_Polygon) const;
		vec3			ClosestPoint(const vec3 &_Point) const;
		bool			RayIntersection(const class CRay &_Ray) const;
		bool			RayIntersection(const class CRay &_Ray, fp32 &_rWeight) const;
		bool			RayIntersection(const class CRay &_Ray, vec3 &_rIntersectionPoint) const;
		bool			RayIntersection(const class CRay &_Ray, vec3 &_rIntersectionPoint, fp32 &_rWeight) const;
		
		const vec3&		Origin()	const { return m_Origin; }
		const vec3&		Normal()	const { return m_Normal; }
		fp32			Distance()	const { return m_Distance; }

	private:
		vec3			m_Origin;
		vec3			m_Normal;
		fp32			m_Distance;
	};

}

#endif
