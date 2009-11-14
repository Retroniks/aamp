// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// File: plane.h
//
// Copyright (C) Markus Buretorp
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

#ifndef FRAMEWORK_MATH_PLANE
#define FRAMEWORK_MATH_PLANE

#include "vec3.h"
#include "vec4.h"

namespace NFramework
{
	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	// Class:		CPlane
	// Description: N/A
	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	class CPlane
	{
	public:
		enum EClass
		{
			CLASS_INFRONT,
			CLASS_BEHIND,
			CLASS_INSIDE,
			CLASS_OUTSIDE,
			CLASS_CUTS
		};

		CPlane() { }
		CPlane(const vec4 &Plane) : m_PlaneCoeff(Plane) { }
		CPlane(fp32 a, fp32 b, fp32 c, fp32 d);
		CPlane(const vec3 &Origin, const vec3 &Normal);
		CPlane(const vec3 &v0, const vec3 &v1, const vec3 &v2);

		EClass 			Classify(const vec3 &Point) const;
		EClass 			Classify(const class CTriangle &Triangle) const;
		EClass 			Classify(const class CAABB &AABB) const;

		void			Flip();

		fp32			GetDistance(const vec3 &Point)		const;
		vec3			GetClosestPoint(const vec3 &Point)	const;
		vec3			GetNormal()							const	{ return m_PlaneCoeff.GetVec3(); }
		fp32			GetDistance()						const	{ return m_PlaneCoeff.w; }
		operator		vec4& ()									{ return m_PlaneCoeff; }
		operator		const vec4& ()						const	{ return m_PlaneCoeff; }
		fp32			operator [] (int i)					const	{ return m_PlaneCoeff[i]; }
		fp32&			operator [] (int i)							{ return m_PlaneCoeff[i]; }

	public:
		vec4			m_PlaneCoeff;
	};

}

#endif
