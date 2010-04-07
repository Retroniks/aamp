// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// File: plane.cpp
//
// Copyright (C) Markus Buretorp
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

#include "geometryutil.h"
#include "linesegment.h"
#include "triangle.h"
#include "plane.h"
#include "aabb.h"
#include "math.h"

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	FPlane
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
FPlane::FPlane(fp32 a, fp32 b, fp32 c, fp32 d)
{
	m_PlaneCoeff = vec4(a, b, c, d) / vec3(a, b, c).GetLength();
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	FPlane
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
FPlane::FPlane(const vec3 &Origin, const vec3 &Normal)
{
	m_PlaneCoeff.x = Normal.x;
	m_PlaneCoeff.y = Normal.y;
	m_PlaneCoeff.z = Normal.z;
	m_PlaneCoeff.w = -Dot(Normal, Origin);
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	FPlane
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
FPlane::FPlane(const vec3 &v0, const vec3 &v1, const vec3 &v2)
{
	vec3 n = TGeometryUtil<fp32>::Polygon_ComputeNormal(v0, v1, v2);

	m_PlaneCoeff.x = n.x;
	m_PlaneCoeff.y = n.y;
	m_PlaneCoeff.z = n.z;
	m_PlaneCoeff.w = -Dot(n, v0);
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	Flip
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void FPlane::Flip()
{
	m_PlaneCoeff = -m_PlaneCoeff;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	Classify
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
FPlane::EClass FPlane::Classify(const vec3 &Point) const
{
	fp32 Distance = GetDistance(Point);

	if (Distance >= 0)
		return CLASS_INFRONT;
	else
		return CLASS_BEHIND;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	Classify
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
FPlane::EClass FPlane::Classify(const CTriangle &Triangle) const
{
	int NumPositive = 0, NumNegative = 0;

	for (int i = 0; i < 3; i++)
	{
		EClass Class = Classify(Triangle.GetVertex(i));

		if (Class == CLASS_INFRONT)
			NumPositive++;
		else if (Class == CLASS_BEHIND)
			NumNegative++;
	}

	if (NumPositive > 0 && NumNegative == 0)
		return CLASS_INFRONT;
	else if (NumPositive == 0 && NumNegative > 0)
		return CLASS_BEHIND;
	else if (NumPositive == 0 && NumNegative == 0)
		return CLASS_INFRONT;
	else
		return CLASS_CUTS;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	Classify
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
FPlane::EClass FPlane::Classify(const CAABB &AABB) const
{
	vec3 v[8];
	AABB.GetPoints(v);

	int NumPositive = 0, NumNegative = 0;

	for (int i = 0; i < 8; i++)
	{
		int Class = Classify(v[i]);

		if (Class == CLASS_INFRONT)
			NumPositive++;
		else
			NumNegative++;
	}

	if (NumPositive > 0 && NumNegative == 0)
		return CLASS_INFRONT;
	else if (NumPositive == 0 && NumNegative > 0)
		return CLASS_BEHIND;
	else
		return CLASS_CUTS;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	GetDistance
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
fp32 FPlane::GetDistance(const vec3 &Point) const
{
	return Dot(m_PlaneCoeff, vec4(Point));
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	GetClosestPoint
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
vec3 FPlane::GetClosestPoint(const vec3 &Point) const
{
	const vec3& n = GetNormal();
	return Point - n * Dot(n, Point) - n*GetDistance();
}
