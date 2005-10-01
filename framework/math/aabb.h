// ----------------------------------------------------------------
// File: aabb.h
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#ifndef _MATH_AABB_
#define _MATH_AABB_

#include "vector3.h"

namespace NMath
{

	//
	// Axis-Aligned Bounding Box
	//
	class CAABB
	{
	public:
		CAABB() { }
		CAABB(const vec3 &_Min, const vec3 &_Max);
		CAABB(const vec3 &_Center, fp32 _HalfSizeX, fp32 _HalfSizeY, fp32 _HalfSizeZ);

		// Overlapping tests
		bool			OverlapsPoint(const vec3 &_Point) const;
		bool			OverlapsTriangle(const class CTriangle &_Triangle) const;
		bool			OverlapsConvexPolygon(const class CConvexPolygon &_Polygon) const;
		bool			OverlapsRay(const class CRay &_Ray) const;
		bool			OverlapsAABB(const CAABB &_AABB) const;

		bool			EnclosesTriangle(const class CTriangle &_Triangle) const;
		bool			EnclosesConvexPolygon(const class CConvexPolygon &_Polygon) const;
		bool			EnclosesAABB(const CAABB &_AABB) const;

	//private:
		vec3			m_Min;
		vec3			m_Max;

		vec3			m_Center;
		vec3			m_Extent;
	};

}

#endif
