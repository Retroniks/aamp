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
#include "ray.h"

using namespace NMath;

// ----------------------------------------------------------------
// Name:		None
// Description: None
// ----------------------------------------------------------------
CPlane::CPlane(const vec3 &_Origin, const vec3 &_Normal) : m_Origin(_Origin), m_Normal(_Normal)
{
	m_Distance = -m_Normal.Dot(m_Origin);
}

// ----------------------------------------------------------------
// Name:		None
// Description: None
// ----------------------------------------------------------------
CPlane::CPlane(const vec3 &_v0, const vec3 &_v1, const vec3 &_v2)
{
	m_Origin = _v0;
	m_Normal = TriangleNormal(_v0, _v1, _v2);
	m_Distance = -m_Normal.Dot(m_Origin);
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
int CPlane::ClassifyPoint(const vec3 &_Point) const
{
	fp32 Distance = m_Normal.Dot(_Point) + m_Distance;

	if (std::fabs(Distance) < 0.001f)
		return EClassify_Coplanar;
	else if (Distance < 0.0f)
		return EClassify_Behind;
	else
		return EClassify_InFront;
}

// ----------------------------------------------------------------
// Name:		ClassifyTriangle
// Description: None
// ----------------------------------------------------------------
int CPlane::ClassifyTriangle(const CTriangle &_Triangle) const
{
	int NumPositive = 0, NumNegative = 0;

	for (int i = 0; i < 3; i++)
	{
		int Class = ClassifyPoint(_Triangle.GetVertex(i));
		
		if (Class == EClassify_InFront)
			NumPositive++;
		else if (Class == EClassify_Behind)
			NumNegative++;
	}

	if (NumPositive > 0 && NumNegative == 0)
		return EClassify_InFront;
	else if (NumPositive == 0 && NumNegative > 0)
		return EClassify_Behind;
	else if (NumPositive == 0 && NumNegative == 0)
		return EClassify_Coplanar;
	else
		return EClassify_Cuts;
}

// ----------------------------------------------------------------
// Name:		ClassifyConvexPolygon
// Description: None
// ----------------------------------------------------------------
int CPlane::ClassifyConvexPolygon(const class CConvexPolygon &_Polygon) const
{
	int NumPositive = 0, NumNegative = 0;

	for (int i = 0; i < _Polygon.m_Vertices.Length(); i++)
	{
		int Class = ClassifyPoint(_Polygon.m_Vertices[i]);
		
		if (Class == EClassify_InFront)
			NumPositive++;
		else if (Class == EClassify_Behind)
			NumNegative++;
	}

	if (NumPositive > 0 && NumNegative == 0)
		return EClassify_InFront;
	else if (NumPositive == 0 && NumNegative > 0)
		return EClassify_Behind;
	else if (NumPositive == 0 && NumNegative == 0)
		return EClassify_Coplanar;
	else
		return EClassify_Cuts;
}

// ----------------------------------------------------------------
// Name:		ClosestPoint
// Description: None
// ----------------------------------------------------------------
vec3 CPlane::ClosestPoint(const vec3 &_Point) const
{
	vec3 u = _Point - m_Origin;

	return m_Origin + u - u.UnitProject(m_Normal);
}

// ----------------------------------------------------------------
// Name:		RayIntersection
// Description: None
// ----------------------------------------------------------------
bool CPlane::RayIntersection(const class CRay &_Ray) const
{
	if ((m_Normal.Dot(_Ray.m_Start) + m_Distance) * (m_Normal.Dot(_Ray.m_End) + m_Distance) > 0)
		return false;

    return true;
}

// ----------------------------------------------------------------
// Name:		RayIntersection
// Description: None
// ----------------------------------------------------------------
bool CPlane::RayIntersection(const class CRay &_Ray, fp32 &_rWeight) const
{
	if ((m_Normal.Dot(_Ray.m_Start) + m_Distance) * (m_Normal.Dot(_Ray.m_End) + m_Distance) > 0)
		return false;

	vec3 Direction = _Ray.m_End - _Ray.m_Start;
	fp32 Numerator = -m_Normal.Dot(_Ray.m_Start) - m_Distance;
	fp32 Denominator =  m_Normal.Dot(Direction);

	if (Denominator == 0.0f)
		_rWeight = 0;
	else
		_rWeight = Numerator / Denominator;

    return true;
}

// ----------------------------------------------------------------
// Name:		RayIntersection
// Description: None
// ----------------------------------------------------------------
bool CPlane::RayIntersection(const class CRay &_Ray, vec3 &_rIntersectionPoint) const
{
	if ((m_Normal.Dot(_Ray.m_Start) + m_Distance) * (m_Normal.Dot(_Ray.m_End) + m_Distance) > 0)
		return false;

	fp32 Numerator = -m_Normal.Dot(_Ray.m_Start) - m_Distance;
	fp32 Denominator =  m_Normal.Dot(_Ray.m_Direction);

	Denominator == 0.0f ? _rIntersectionPoint = _Ray.m_Start : _rIntersectionPoint = _Ray.m_Start + _Ray.m_Direction * (Numerator / Denominator);

    return true;
}

// ----------------------------------------------------------------
// Name:		RayIntersection
// Description: None
// ----------------------------------------------------------------
bool CPlane::RayIntersection(const class CRay &_Ray, vec3 &_rIntersectionPoint, fp32 &_rWeight) const
{
	if ((m_Normal.Dot(_Ray.m_Start) + m_Distance) * (m_Normal.Dot(_Ray.m_End) + m_Distance) > 0)
		return false;

	vec3 Direction = _Ray.m_End - _Ray.m_Start;
	fp32 Numerator = -m_Normal.Dot(_Ray.m_Start) - m_Distance;
	fp32 Denominator =  m_Normal.Dot(Direction);

	if (Denominator == 0.0f)
	{
		_rIntersectionPoint = _Ray.m_Start;
		_rWeight = 0;
	}
	else
	{
		_rWeight = Numerator / Denominator;
		_rIntersectionPoint = _Ray.m_Start + Direction * _rWeight;
	}

    return true;
}
