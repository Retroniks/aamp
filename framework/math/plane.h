// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// File: plane.h
//
// Copyright (C) Markus Buretorp
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

#ifndef FRAMEWORK_MATH_PLANE
#define FRAMEWORK_MATH_PLANE

#include "vec3.h"
#include "vec4.h"

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Class:		FPlane
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
class FPlane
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

	FPlane() { }
	FPlane(const vec4 &Plane) : m_PlaneCoeff(Plane) { }
	FPlane(fp32 a, fp32 b, fp32 c, fp32 d);
	FPlane(const vec3 &Origin, const vec3 &Normal);
	FPlane(const vec3 &v0, const vec3 &v1, const vec3 &v2);

	EClass 			Classify(const vec3 &Point) const;
	EClass 			Classify(const class FTriangle &Triangle) const;
	EClass 			Classify(const class FBoundBox &BoundBox) const;

	void			Flip();

	vec3			GetNormal()							const	{ return m_PlaneCoeff.GetVec3(); }
	fp32			GetDistance()						const	{ return m_PlaneCoeff.w; }
	fp32			GetDistance(const vec3 &Point)		const	{ return Dot(m_PlaneCoeff, vec4(Point)); }
	vec3			GetClosestPoint(const vec3 &Point)	const;

	operator		vec4& ()									{ return m_PlaneCoeff; }
	operator		const vec4& ()						const	{ return m_PlaneCoeff; }
	fp32			operator [] (int i)					const	{ return m_PlaneCoeff[i]; }
	fp32&			operator [] (int i)							{ return m_PlaneCoeff[i]; }

public:
	vec4			m_PlaneCoeff;
};

#endif
