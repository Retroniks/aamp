// ----------------------------------------------------------------
// File: convexpolygon.h
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#ifndef _MATH_CONVEXPOLYGON_
#define _MATH_CONVEXPOLYGON_

#include <framework/func/vector.h>
#include "plane.h"

namespace NMath
{

	//
	// Convex GetPolygon
	//
	//
	class CConvexPolygon
	{
	public:
		CConvexPolygon() { }
		CConvexPolygon(const vec3 &a, const vec3 &b, const vec3 &c);
		CConvexPolygon(const vec3 &a, const vec3 &b, const vec3 &c, const vec3 &d);

		bool	PointInside(const vec3 &_Point) const;
		bool	Clip(const CPlane &_Plane);
		bool	Split(const CPlane &_Plane, CConvexPolygon &_rPosPolygon, CConvexPolygon &_rNegPolygon);

		NFramework::TVector<vec3> m_Vertices;
	};

}

#endif
