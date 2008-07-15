// ----------------------------------------------------------------
// File: convexpolygon.h
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#ifndef FRAMEWORK_MATH_CONVEXPOLYGON
#define FRAMEWORK_MATH_CONVEXPOLYGON

#include <framework/base/array.h>
#include "plane.h"

namespace NFramework
{
	using namespace NFramework;

	//
	// Convex Polygon
	//
	class CConvexPolygon
	{
	public:
		CConvexPolygon() { }
		CConvexPolygon(const vec3 &a, const vec3 &b, const vec3 &c);
		CConvexPolygon(const vec3 &a, const vec3 &b, const vec3 &c, const vec3 &d);

		bool			Clip(const CPlane &Plane);
		bool			Split(const CPlane &Plane, CConvexPolygon &rPosPolygon, CConvexPolygon &rNegPolygon);
		bool			OverlapsPoint(const vec3 &Point) const;

		TArray<vec3>	m_Vertices;

	private:
		bool			InsertUnique(TArray<vec3> &v, const vec3& e) const;
	};

}

#endif
