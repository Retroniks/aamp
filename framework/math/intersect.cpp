// ----------------------------------------------------------------
// File: intersect.cpp
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#include "plane.h"
#include "sphere.h"
#include "linesegment.h"
#include "intersect.h"

using namespace NFramework;

// ----------------------------------------------------------------
// Name:		QueryIntersection
// Description: None
// ----------------------------------------------------------------
bool NFramework::QueryIntersection(const CLineSegment &Line, const CPlane &Plane, SRayIntersection &rIntersect)
{
	const vec4 &p = Plane.GetPlane();

	// If both ends are on the same side, not intersecting
	if (p.Dot(Line.GetStartPoint()) * p.Dot(Line.GetEndPoint()) > 0)
		return false;

	vec3 Direction = Line.GetEndPoint() - Line.GetStartPoint();
	fp32 Numerator = -p.Dot(vec4(Line.GetStartPoint(), 1));
	fp32 Denominator = p.Dot(vec4(Direction, 0));
	fp32 t = Numerator / Denominator;

	rIntersect.m_Distance = t;
	rIntersect.m_Position = Line.GetStartPoint() + t * Direction;

	return true;
}

// ----------------------------------------------------------------
// Name:		QueryIntersection
// Description: None
// ----------------------------------------------------------------
bool NFramework::QueryIntersection(const CLineSegment &Line, const CSphere &Sphere, SRayIntersection &rIntersect)
{
	fp32 r = Sphere.GetRadius();
	vec3 Dist = Line.GetStartPoint() - Sphere.GetPosition();

	float B = Dist.Dot(Line.GetDirection());
	float C = Dist.Dot(Dist) - r*r;
	float D = B*B - C;

	if (D > 0.0f)
	{
		fp32 t = -B - Sqrt(D);
		rIntersect.m_Distance = t;
		rIntersect.m_Position = Line.GetStartPoint() + t * Line.GetDirection();
		return true;
	}
	else
		return false;
}
