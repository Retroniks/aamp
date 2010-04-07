// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// File: intersect.h
//
// Copyright (C) Markus Buretorp
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

#ifndef FRAMEWORK_INTERSECT
#define FRAMEWORK_INTERSECT

#include <framework/base/base.h>
#include <framework/math/vec3.h>

// Forward declarations
class CAABB;
class FPlane;
class CSphere;
class CTriangle;
class CLineSegment;

// Structures
struct SRayIntersection
{
	vec3 m_Position;
	vec3 m_Normal;
	fp32 m_Distance;
};

// Intersection functions
bool QueryIntersection(const CLineSegment &, const FPlane &, SRayIntersection &);
bool QueryIntersection(const CLineSegment &, const CSphere &, SRayIntersection &);
bool QueryIntersection(const CLineSegment &, const CTriangle &, SRayIntersection &);

#endif
