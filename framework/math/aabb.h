// ----------------------------------------------------------------
// File: aabb.h
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#ifndef FRAMEWORK_MATH_AABB
#define FRAMEWORK_MATH_AABB

#include "vec3.h"

namespace NFramework
{

	//
	// Axis-Aligned Bounding Box
	//
	class CAABB
	{
	public:
		CAABB();
		CAABB(const vec3 &Min, const vec3 &Max);
		CAABB(const vec3 &Center, fp32 ExtentX, fp32 ExtentY, fp32 ExtentZ);

		void			Union(const vec3 &Point);
		void			Union(const CAABB &);
		void			Displace(const vec3 &);
		void			Render() const;

		bool			OverlapsPoint(const vec3 &Point) const;
		bool			OverlapsTriangle(const class CTriangle &Triangle) const;
		bool			OverlapsConvexPolygon(const class CConvexPolygon &Polygon) const;
		bool			OverlapsRay(const class CLineSegment &Ray) const;
		bool			OverlapsAABB(const CAABB &AABB) const;
		bool			OverlapsSphere(const class CSphere &) const;

		bool			EnclosesTriangle(const class CTriangle &Triangle) const;
		bool			EnclosesConvexPolygon(const class CConvexPolygon &Polygon) const;
		bool			EnclosesAABB(const CAABB &AABB) const;

		void			GetCornerPoints(vec3 aPoints[8]) const;

		const vec3&		GetCenter() const { return m_Center; }
		const vec3&		GetExtent() const { return m_Extent; }
		const vec3&		GetMin()	const { return m_Min; }
		const vec3&		GetMax()	const { return m_Max; }

	private:
		vec3			m_Min;
		vec3			m_Max;
		vec3			m_Center;
		vec3			m_Extent;
	};

}

#endif
