// ----------------------------------------------------------------
// File: plane.h
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#ifndef FRAMEWORK_MATH_PLANE
#define FRAMEWORK_MATH_PLANE

#include "vec3.h"
#include "vec4.h"

namespace NFramework
{
	// Plane
	class CPlane
	{
	public:
		enum EClassification
		{
			CLASSIFY_INFRONT,
			CLASSIFY_BEHIND,
			CLASSIFY_INSIDE,
			CLASSIFY_OUTSIDE,
			CLASSIFY_CUTS
		};

		CPlane() { }
		CPlane(const vec4 &Plane) : m_Plane(Plane) { }
		CPlane(fp32 a, fp32 b, fp32 c, fp32 d);
		CPlane(const vec3 &Origin, const vec3 &Normal);
		CPlane(const vec3 &v0, const vec3 &v1, const vec3 &v2);

		void		Flip();

		EClassification ClassifyPoint(const vec3 &Point) const;
		EClassification ClassifyTriangle(const class CTriangle &Triangle) const;
		EClassification ClassifyConvexPolygon(const class CConvexPolygon &Polygon) const;
		EClassification ClassifyAABB(const class CAABB &AABB) const;

		fp32		GetDistance(const vec3 &Point) const;
		vec3		GetClosestPoint(const vec3 &Point) const;

		const vec4& GetPlaneEq()		const	{ return m_Plane; }
		vec3		GetNormal()		const	{ return m_Plane.GetVec3(); }
		fp32		GetDistance()	const	{ return m_Plane.w; }

	private:
		vec4		m_Plane;
	};

}

#endif
