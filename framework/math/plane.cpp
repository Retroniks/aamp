// ----------------------------------------------------------------
// File: plane.cpp
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#include <cmath>
#include "math.h"
#include "convexpolygon.h"
#include "triangle.h"
#include "plane.h"
#include "aabb.h"
#include "ray.h"

using namespace NFramework;

// ----------------------------------------------------------------
// Name:		None
// Description: None
// ----------------------------------------------------------------
CPlane::CPlane(fp32 a, fp32 b, fp32 c, fp32 d)
{
	vec3 n(a, b, c);

	float invlen = 1.0f / n.GetLength();
	m_Normal = n * invlen;
	m_Distance = d * invlen;
	m_Origin = m_Distance * m_Normal;
}

// ----------------------------------------------------------------
// Name:		None
// Description: None
// ----------------------------------------------------------------
CPlane::CPlane(const vec3 &Origin, const vec3 &Normal)
{
	m_Origin = Origin;
	m_Normal = Normal;
	m_Distance = -m_Normal.Dot(Origin);
}

// ----------------------------------------------------------------
// Name:		None
// Description: None
// ----------------------------------------------------------------
CPlane::CPlane(const vec3 &v0, const vec3 &v1, const vec3 &v2)
{
	m_Origin = v0;
	m_Normal = ComputeFaceNormal(v0, v1, v2);
	m_Distance = -m_Normal.Dot(v0);
}

// ----------------------------------------------------------------
// Name:		Flip
// Description: None
// ----------------------------------------------------------------
void CPlane::Flip()
{
	m_Normal = -m_Normal;
	m_Distance = -m_Distance;
}

// ----------------------------------------------------------------
// Name:		ClassifyPoint
// Description: None
// ----------------------------------------------------------------
int CPlane::ClassifyPoint(const vec3 &Point) const
{
	fp32 Distance = GetDistance(Point);

	if (std::fabs(Distance) < 0.001f)
		return CLASSIFY_COPLANAR;
	else if (Distance < 0.0f)
		return CLASSIFY_BEHIND;
	else
		return CLASSIFY_INFRONT;
}

// ----------------------------------------------------------------
// Name:		ClassifyTriangle
// Description: None
// ----------------------------------------------------------------
int CPlane::ClassifyTriangle(const CTriangle &Triangle) const
{
	int NumPositive = 0, NumNegative = 0;

	for (int i = 0; i < 3; i++)
	{
		int Class = ClassifyPoint(Triangle.GetVertex(i));
		
		if (Class == CLASSIFY_INFRONT)
			NumPositive++;
		else if (Class == CLASSIFY_BEHIND)
			NumNegative++;
	}

	if (NumPositive > 0 && NumNegative == 0)
		return CLASSIFY_INFRONT;
	else if (NumPositive == 0 && NumNegative > 0)
		return CLASSIFY_BEHIND;
	else if (NumPositive == 0 && NumNegative == 0)
		return CLASSIFY_COPLANAR;
	else
		return CLASSIFY_CUTS;
}

// ----------------------------------------------------------------
// Name:		ClassifyConvexPolygon
// Description: None
// ----------------------------------------------------------------
int CPlane::ClassifyConvexPolygon(const class CConvexPolygon &Polygon) const
{
	int NumPositive = 0, NumNegative = 0;

	for (int i = 0; i < Polygon.m_Vertices.GetLength(); i++)
	{
		int Class = ClassifyPoint(Polygon.m_Vertices[i]);

		if (Class == CLASSIFY_INFRONT)
			NumPositive++;
		else if (Class == CLASSIFY_BEHIND)
			NumNegative++;
	}

	if (NumPositive > 0 && NumNegative == 0)
		return CLASSIFY_INFRONT;
	else if (NumPositive == 0 && NumNegative > 0)
		return CLASSIFY_BEHIND;
	else if (NumPositive == 0 && NumNegative == 0)
		return CLASSIFY_COPLANAR;
	else
		return CLASSIFY_CUTS;
}

// ----------------------------------------------------------------
// Name:		ClassifyAABB
// Description: None
// ----------------------------------------------------------------
int CPlane::ClassifyAABB(const CAABB &AABB) const
{
	vec3 v[8];
	AABB.GetCornerPoints(v);

	int NumPositive = 0, NumNegative = 0;

	for (int i = 0; i < 8; i++)
	{
		int Class = ClassifyPoint(v[i]);

		if (Class == CLASSIFY_INFRONT)
			NumPositive++;
		else if (Class == CLASSIFY_BEHIND)
			NumNegative++;
	}

	if (NumPositive > 0 && NumNegative == 0)
		return CLASSIFY_INFRONT;
	else if (NumPositive == 0 && NumNegative > 0)
		return CLASSIFY_BEHIND;
	else
		return CLASSIFY_CUTS;
}

// ----------------------------------------------------------------
// Name:		GetDistance
// Description: None
// ----------------------------------------------------------------
float CPlane::GetDistance(const vec3 &Point) const
{
	return m_Normal.Dot(Point) + m_Distance;
}

// ----------------------------------------------------------------
// Name:		GetClosestPoint
// Description: None
// ----------------------------------------------------------------
vec3 CPlane::GetClosestPoint(const vec3 &Point) const
{
	vec3 u = Point - m_Origin;

	return m_Origin + u - u.UnitProject(m_Normal);
}

// ----------------------------------------------------------------
// Name:		RayIntersection
// Description: None
// ----------------------------------------------------------------
bool CPlane::RayIntersection(const CRay &Ray) const
{
	if ((m_Normal.Dot(Ray.m_Start) + m_Distance) * (m_Normal.Dot(Ray.m_End) + m_Distance) > 0)
		return false;

    return true;
}

// ----------------------------------------------------------------
// Name:		RayIntersection
// Description: None
// ----------------------------------------------------------------
bool CPlane::RayIntersection(const class CRay &Ray, fp32 &rWeight) const
{
	if ((m_Normal.Dot(Ray.m_Start) + m_Distance) * (m_Normal.Dot(Ray.m_End) + m_Distance) > 0)
		return false;

	vec3 Direction = Ray.m_End - Ray.m_Start;
	fp32 Numerator = -m_Normal.Dot(Ray.m_Start) - m_Distance;
	fp32 Denominator = m_Normal.Dot(Direction);

	if (Denominator == 0.0f)
		rWeight = 0;
	else
		rWeight = Numerator / Denominator;

    return true;
}

// ----------------------------------------------------------------
// Name:		RayIntersection
// Description: None
// ----------------------------------------------------------------
bool CPlane::RayIntersection(const class CRay &Ray, vec3 &rIntersectionPoint) const
{
	if ((m_Normal.Dot(Ray.m_Start) + m_Distance) * (m_Normal.Dot(Ray.m_End) + m_Distance) > 0)
		return false;

	fp32 Numerator = -m_Normal.Dot(Ray.m_Start) - m_Distance;
	fp32 Denominator =  m_Normal.Dot(Ray.m_Direction);

	Denominator == 0.0f ? rIntersectionPoint = Ray.m_Start : rIntersectionPoint = Ray.m_Start + Ray.m_Direction * (Numerator / Denominator);

    return true;
}

// ----------------------------------------------------------------
// Name:		RayIntersection
// Description: None
// ----------------------------------------------------------------
bool CPlane::RayIntersection(const class CRay &Ray, vec3 &rIntersectionPoint, fp32 &rWeight) const
{
	if ((m_Normal.Dot(Ray.m_Start) + m_Distance) * (m_Normal.Dot(Ray.m_End) + m_Distance) > 0)
		return false;

	vec3 Direction = Ray.m_End - Ray.m_Start;
	fp32 Numerator = -m_Normal.Dot(Ray.m_Start) - m_Distance;
	fp32 Denominator =  m_Normal.Dot(Direction);

	if (Denominator == 0.0f)
	{
		rIntersectionPoint = Ray.m_Start;
		rWeight = 0;
	}
	else
	{
		rWeight = Numerator / Denominator;
		rIntersectionPoint = Ray.m_Start + Direction * rWeight;
	}

    return true;
}
