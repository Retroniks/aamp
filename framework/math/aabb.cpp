// ----------------------------------------------------------------
// File: aabb.h
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#include "convexpolygon.h"
#include "triangle.h"
#include "ray.h"
#include "aabb.h"

using namespace NMath;

// ----------------------------------------------------------------
// Name:		None
// Description: None
// ----------------------------------------------------------------
CAABB::CAABB(const vec3 &_Min, const vec3 &_Max) : m_Min(_Min), m_Max(_Max)
{
	m_Center = (_Min + _Max) * 0.5f;
	m_Extent = (_Max - _Min) * 0.5f;
}

// ----------------------------------------------------------------
// Name:		None
// Description: None
// ----------------------------------------------------------------
CAABB::CAABB(const vec3 &_Center, fp32 _HalfSizeX, fp32 _HalfSizeY, fp32 _HalfSizeZ) : m_Center(_Center), m_Extent(_HalfSizeX, _HalfSizeY, _HalfSizeZ)
{
	m_Min = m_Center - m_Extent;
	m_Max = m_Center + m_Extent;
}

// ----------------------------------------------------------------
// Name:		OverlapsPoint
// Description: None
// ----------------------------------------------------------------
bool CAABB::OverlapsPoint(const vec3 &_Point) const
{
	if (_Point.x >= m_Min.x && _Point.x <= m_Max.x &&
		_Point.y >= m_Min.y && _Point.y <= m_Max.y &&
		_Point.z >= m_Min.z && _Point.z <= m_Max.z)
		return true;

	return false;
}

// ----------------------------------------------------------------
// Name:		OverlapsTriangle
// Description: None
// ----------------------------------------------------------------
bool CAABB::OverlapsTriangle(const CTriangle &_Triangle) const
{
	/*======================== X-tests ========================*/
	#define AXISTEST_X01(a,  b,  fa,  fb)							    \
		p0 = a*v0.y - b*v0.z;										\
		p2 = a*v2.y - b*v2.z;										\
		if (p0 < p2) { Min_=p0; Max_=p2; } else { Min_=p2; Max_=p0; }	\
		rad = fa * m_Extent.y + fb * m_Extent.z;						\
		if (Min_ > rad || Max_ < -rad) return 0;

	#define AXISTEST_X2(a,  b,  fa,  fb)								\
		p0 = a*v0.y - b*v0.z;										\
		p1 = a*v1.y - b*v1.z;										\
		if (p0 < p1) { Min_=p0; Max_=p1; } else { Min_=p1; Max_=p0; }	\
		rad = fa * m_Extent.y + fb * m_Extent.z;						\
		if (Min_ > rad || Max_ < -rad) return 0;

	/*======================== Y-tests ========================*/
	#define AXISTEST_Y02(a,  b,  fa,  fb)								\
		p0 = -a*v0.x + b*v0.z;										\
		p2 = -a*v2.x + b*v2.z;										\
		if (p0 < p2) { Min_=p0; Max_=p2; } else { Min_=p2; Max_=p0; }	\
		rad = fa * m_Extent.x + fb * m_Extent.z;						\
		if ( Min_ > rad || Max_ < -rad) return 0;

	#define AXISTEST_Y1(a,  b,  fa,  fb)								\
		p0 = -a*v0.x + b*v0.z;										\
		p1 = -a*v1.x + b*v1.z;										\
		if (p0 < p1) { Min_=p0; Max_=p1; } else { Min_=p1; Max_=p0; }	\
		rad = fa * m_Extent.x + fb * m_Extent.z;						\
		if (Min_ > rad || Max_ < -rad) return 0;

	/*======================== Z-tests ========================*/
	#define AXISTEST_Z12(a,  b,  fa,  fb)								\
		p1 = a*v1.x - b*v1.y;										\
		p2 = a*v2.x - b*v2.y;										\
		if (p2 < p1) { Min_=p2; Max_=p1; } else { Min_=p1; Max_=p2; }	\
		rad = fa * m_Extent.x + fb * m_Extent.y;						\
		if (Min_ > rad || Max_ < -rad) return 0;

	#define AXISTEST_Z0(a,  b,  fa,  fb)								\
		p0 = a*v0.x - b*v0.y;										\
		p1 = a*v1.x - b*v1.y;										\
		if (p0 < p1) { Min_=p0; Max_=p1; } else { Min_=p1; Max_=p0; }	\
		rad = fa * m_Extent.x + fb * m_Extent.y;						\
		if (Min_ > rad || Max_ < -rad) return 0;

	vec3 v0, v1, v2;
	vec3 e0, e1, e2;

	fp32 Min_, Max_, p0, p1, p2, rad, fex, fey, fez;

	v0 = _Triangle.GetVertex(0) - m_Center;
	v1 = _Triangle.GetVertex(1) - m_Center;
	v2 = _Triangle.GetVertex(2) - m_Center;

	e0 = v1 - v0;
	e1 = v2 - v1;
	e2 = v0 - v2;

	/* Bullet 3:  */
	/*  test the 9 tests first (this was faster) */
	fex = NFoo::abs(e0.x);
	fey = NFoo::abs(e0.y);
	fez = NFoo::abs(e0.z);
	AXISTEST_X01(e0.z,  e0.y,  fez,  fey);
	AXISTEST_Y02(e0.z,  e0.x,  fez,  fex);
	AXISTEST_Z12(e0.y,  e0.x,  fey,  fex);

	fex = NFoo::abs(e1.x);
	fey = NFoo::abs(e1.y);
	fez = NFoo::abs(e1.z);
	AXISTEST_X01(e1.z,  e1.y,  fez,  fey);
	AXISTEST_Y02(e1.z,  e1.x,  fez,  fex);
	AXISTEST_Z0(e1.y,  e1.x,  fey,  fex);

	fex = NFoo::abs(e2.x);
	fey = NFoo::abs(e2.y);
	fez = NFoo::abs(e2.z);
	AXISTEST_X2(e2.z,  e2.y,  fez,  fey);
	AXISTEST_Y1(e2.z,  e2.x,  fez,  fex);
	AXISTEST_Z12(e2.y,  e2.x,  fey,  fex);

	// 1.

	// Test in X-direction
	Min_ = Min(v0.x, Min(v1.x, v2.x));
	Max_ = Max(v0.x, Max(v1.x, v2.x));

	if (Min_ > m_Extent.x || Max_ < -m_Extent.x)
		return false;

	// Test in Y-direction
	Min_ = Min(v0.y, Min(v1.y, v2.y));
	Max_ = Max(v0.y, Max(v1.y, v2.y));

	if (Min_ > m_Extent.y || Max_ < -m_Extent.y)
		return false;

	// Test in Z-direction
	Min_ = Min(v0.z, Min(v1.z, v2.z));
	Max_ = Max(v0.z, Max(v1.z, v2.z));

	if (Min_ > m_Extent.z || Max_ < -m_Extent.z)
		return false;

	// 2. Plane Intersection?
	vec3 Normal = _Triangle.Plane().Normal();
	fp32 D = -Normal.Dot(v0);  // Plane eq: normal.x + d = 0

	vec3 VMin, VMax;

	if (Normal.x > 0.0f)
	{
		VMin.x = -m_Extent.x;
		VMax.x =  m_Extent.x;
	}
	else
	{
		VMin.x =  m_Extent.x;
		VMax.x = -m_Extent.x;
	}

	if (Normal.y > 0.0f)
	{
		VMin.y = -m_Extent.y;
		VMax.y =  m_Extent.y;
	}
	else
	{
		VMin.y =  m_Extent.y;
		VMax.y = -m_Extent.y;
	}

	if (Normal.z > 0.0f)
	{
		VMin.z = -m_Extent.z;
		VMax.z =  m_Extent.z;
	}
	else
	{
		VMin.z =  m_Extent.z;
		VMax.z = -m_Extent.z;
	}

	if (Normal.Dot(VMin) + D > 0.0f)
		return false;

	if (Normal.Dot(VMax) + D >= 0.0f)
		return true;

	return false;
}

// ----------------------------------------------------------------
// Name:		OverlapsConvexPolygon
// Description: None
// ----------------------------------------------------------------
bool CAABB::OverlapsConvexPolygon(const CConvexPolygon &_Polygon) const
{
	if (_Polygon.m_Vertices.Length() < 2)
		return false;

	CTriangle Tri(_Polygon.m_Vertices[0], _Polygon.m_Vertices[1], _Polygon.m_Vertices[2]);

	if (OverlapsTriangle(Tri))
		return true;

	for (int i = 2; i < _Polygon.m_Vertices.Length() - 1; i++)
	{
		Tri.SetVertex(1, _Polygon.m_Vertices[i]);
		Tri.SetVertex(2, _Polygon.m_Vertices[i + 1]);
		Tri.Rebuild();

		if (OverlapsTriangle(Tri))
			return true;
	}

	return false;
}

// ----------------------------------------------------------------
// Name:		OverlapsAABB
// Description: None
// ----------------------------------------------------------------
bool CAABB::OverlapsAABB(const CAABB &_AABB) const
{
	const vec3 v = m_Center - _AABB.m_Center;

	return	NFoo::abs(v.x) <= m_Extent.x + _AABB.m_Extent.x &&
			NFoo::abs(v.y) <= m_Extent.y + _AABB.m_Extent.y &&
			NFoo::abs(v.z) <= m_Extent.z + _AABB.m_Extent.z;
}

// ----------------------------------------------------------------
// Name:		OverlapsConvexPolygon
// Description: None
// ----------------------------------------------------------------
bool CAABB::EnclosesConvexPolygon(const CConvexPolygon &_Polygon) const
{
	for (int i = 0; i < _Polygon.m_Vertices.Length(); i++)
		if (!OverlapsPoint(_Polygon.m_Vertices[i]))
			return false;

	return true;
}
