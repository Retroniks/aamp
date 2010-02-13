// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// File: aabb.h
//
// Copyright (C) Markus Buretorp
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

#ifndef FRAMEWORK_MATH_AABB
#define FRAMEWORK_MATH_AABB

#include "vec3.h"
#include "mat4.h"

namespace NFramework
{
	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	// Class:		CAABB
	// Description: Axis-aligned bounding box
	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	class CAABB
	{
	public:
		CAABB();
		CAABB(const vec3 *pP, int nP);
		CAABB(const vec3 &Min, const vec3 &Max);
		CAABB(const vec3 &Center, fp32 ExtentX, fp32 ExtentY, fp32 ExtentZ);

		void			SetInifinite();
		void			Invalidate();
		void			Union(const vec3 &P);
		void			Union(const vec3 *pP, int nP);
		void			Union(const CAABB &);
		void			Translate(const vec3 &);
		void			Enlarge(fp32 Amount);

		bool			OverlapsPoint(const vec3 &Point) const;
		bool			OverlapsTriangle(const class CTriangle &Triangle) const;
		bool			OverlapsRay(const class CLineSegment &Ray) const;
		bool			OverlapsAABB(const CAABB &AABB) const;
		bool			OverlapsSphere(const class CSphere &) const;

		bool			EnclosesTriangle(const class CTriangle &Triangle) const;
		bool			EnclosesAABB(const CAABB &AABB) const;

		void			GetPoints(vec3 pPoints[8]) const;
		CAABB			GetTransformedAABB(const mat4 &) const;

		const vec3&		GetCenter() const { return m_Center; }
		const vec3&		GetExtent() const { return m_Extent; }
		const vec3&		GetMin()	const { return m_Min; }
		const vec3&		GetMax()	const { return m_Max; }

	private:
		vec3			m_Min;
		vec3			m_Max;
		vec3			m_Center;	// FIXME: Remove to reduce size
		vec3			m_Extent;	// FIXME: Remove to reduce size
	};

}

#endif
