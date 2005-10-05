// ----------------------------------------------------------------
// File: plane.h
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#ifndef FRAMEWORK_MATH_PLANE
#define FRAMEWORK_MATH_PLANE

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
		CPlane(const vec3 &Origin, const vec3 &Normal);
		CPlane(const vec3 &v0, const vec3 &v1, const vec3 &v2);

		void			Flip();

		int				ClassifyPoint(const vec3 &Point) const;
		int				ClassifyTriangle(const class CTriangle &Triangle) const;
		int				ClassifyConvexPolygon(const class CConvexPolygon &Polygon) const;
		vec3			ClosestPoint(const vec3 &Point) const;

		bool			RayIntersection(const class CRay &Ray) const;
		bool			RayIntersection(const class CRay &Ray, fp32 &rWeight) const;
		bool			RayIntersection(const class CRay &Ray, vec3 &rIntersectionPoint) const;
		bool			RayIntersection(const class CRay &Ray, vec3 &rIntersectionPoint, fp32 &rWeight) const;
		
		const vec3&		GetOrigin()		const { return m_Origin; }
		const vec3&		GetNormal()		const { return m_Normal; }
		fp32			GetDistance()	const { return m_Distance; }

	private:
		vec3			m_Origin;
		vec3			m_Normal;
		fp32			m_Distance;
	};

}

#endif
