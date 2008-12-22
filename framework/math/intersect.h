// ----------------------------------------------------------------
// File: intersect.h
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#ifndef FRAMEWORK_INTERSECT
#define FRAMEWORK_INTERSECT

#include <framework/base/base.h>
#include <framework/math/vec3.h>

namespace NFramework
{
	// Forward declarations
	class CAABB;
	class CPlane;
	class CSphere;
	class CTriangle;
	class CLineSegment;
	class CConvexPolygon;

	// Structures
	struct SRayIntersection
	{
		vec3 m_Position;
		vec3 m_Normal;
		fp32 m_Distance;
	};

	// Intersection functions
	bool QueryIntersection(const CLineSegment &, const CPlane &, SRayIntersection &);
	bool QueryIntersection(const CLineSegment &, const CSphere &, SRayIntersection &);
	bool QueryIntersection(const CLineSegment &, const CTriangle &, SRayIntersection &);
	bool QueryIntersection(const CLineSegment &, const CConvexPolygon &, SRayIntersection &);
}

#endif
