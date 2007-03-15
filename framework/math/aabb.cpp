// ----------------------------------------------------------------
// File: aabb.h
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#include <framework/opengl/vertexarray.h>
#include "convexpolygon.h"
#include "triangle.h"
#include "sphere.h"
#include "aabb.h"
#include "ray.h"

using namespace NFramework;

// ----------------------------------------------------------------
// Name:		None
// Description: None
// ----------------------------------------------------------------
CAABB::CAABB()
{
}

// ----------------------------------------------------------------
// Name:		None
// Description: None
// ----------------------------------------------------------------
CAABB::CAABB(const vec3 &Min, const vec3 &Max) : m_Min(Min), m_Max(Max)
{
	m_Center = (Min + Max) * 0.5f;
	m_Extent = Max - m_Center;
}

// ----------------------------------------------------------------
// Name:		None
// Description: None
// ----------------------------------------------------------------
CAABB::CAABB(const vec3 &Center, fp32 ExtentX, fp32 ExtentY, fp32 ExtentZ) : m_Center(Center), m_Extent(ExtentX, ExtentY, ExtentZ)
{
	m_Min = m_Center - m_Extent;
	m_Max = m_Center + m_Extent;
}

// ----------------------------------------------------------------
// Name:		Union
// Description: None
// ----------------------------------------------------------------
void CAABB::Union(const vec3 &Point)
{
	if (m_Min.x > Point.x)
		m_Min.x = Point.x;
	if (m_Min.y > Point.y)
		m_Min.y = Point.y;
	if (m_Min.z > Point.z)
		m_Min.z = Point.z;

	if (m_Max.x < Point.x)
		m_Max.x = Point.x;
	if (m_Max.y < Point.y)
		m_Max.y = Point.y;
	if (m_Max.z < Point.z)
		m_Max.z = Point.z;

	m_Center = (m_Min + m_Max) * 0.5f;
	m_Extent = m_Max - m_Center;
}

// ----------------------------------------------------------------
// Name:		Union
// Description: None
// ----------------------------------------------------------------
void CAABB::Union(const CAABB &a)
{
	if (m_Min.x > a.m_Min.x)
		m_Min.x = a.m_Min.x;
	if (m_Min.y > a.m_Min.y)
		m_Min.y = a.m_Min.y;
	if (m_Min.z > a.m_Min.z)
		m_Min.z = a.m_Min.z;

	if (m_Max.x < a.m_Max.x)
		m_Max.x = a.m_Max.x;
	if (m_Max.y < a.m_Max.y)
		m_Max.y = a.m_Max.y;
	if (m_Max.z < a.m_Max.z)
		m_Max.z = a.m_Max.z;

	m_Center = (m_Min + m_Max) * 0.5f;
	m_Extent = m_Max - m_Center;
}

// ----------------------------------------------------------------
// Name:		Displace
// Description: None
// ----------------------------------------------------------------
void CAABB::Displace(const vec3 &d)
{
	m_Min += d;
	m_Max += d;
	m_Center += d;
}

// ----------------------------------------------------------------
// Name:		OverlapsPoint
// Description: None
// ----------------------------------------------------------------
bool CAABB::OverlapsPoint(const vec3 &Point) const
{
	if (Point.x >= m_Min.x && Point.x <= m_Max.x &&
		Point.y >= m_Min.y && Point.y <= m_Max.y &&
		Point.z >= m_Min.z && Point.z <= m_Max.z)
		return true;

	return false;
}

// ----------------------------------------------------------------
// Name:		OverlapsTriangle
// Description: None
// ----------------------------------------------------------------
bool CAABB::OverlapsTriangle(const CTriangle &Triangle) const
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

	v0 = Triangle.GetVertex(0) - m_Center;
	v1 = Triangle.GetVertex(1) - m_Center;
	v2 = Triangle.GetVertex(2) - m_Center;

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
	vec3 Normal = Triangle.GetPlane().GetNormal();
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
bool CAABB::OverlapsConvexPolygon(const CConvexPolygon &Polygon) const
{
	if (Polygon.m_Vertices.GetLength() < 2)
		return false;

	CTriangle Tri(Polygon.m_Vertices[0], Polygon.m_Vertices[1], Polygon.m_Vertices[2]);

	if (OverlapsTriangle(Tri))
		return true;

	for (int i = 2; i < Polygon.m_Vertices.GetLength() - 1; i++)
	{
		Tri.SetVertex(1, Polygon.m_Vertices[i]);
		Tri.SetVertex(2, Polygon.m_Vertices[i + 1]);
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
bool CAABB::OverlapsAABB(const CAABB &AABB) const
{
	const vec3 v = m_Center - AABB.m_Center;

	return	NFoo::abs(v.x) <= m_Extent.x + AABB.m_Extent.x &&
			NFoo::abs(v.y) <= m_Extent.y + AABB.m_Extent.y &&
			NFoo::abs(v.z) <= m_Extent.z + AABB.m_Extent.z;
}

// ----------------------------------------------------------------
// Name:		OverlapsConvexPolygon
// Description: None
// ----------------------------------------------------------------
bool CAABB::EnclosesConvexPolygon(const CConvexPolygon &Polygon) const
{
	for (int i = 0; i < Polygon.m_Vertices.GetLength(); i++)
		if (!OverlapsPoint(Polygon.m_Vertices[i]))
			return false;

	return true;
}

// ----------------------------------------------------------------
// Name:		OverlapsConvexPolygon
// Description: Arvo's Algorithm
// ----------------------------------------------------------------
bool CAABB::OverlapsSphere(const CSphere &Sphere) const
{
	fp32 d = 0, a;

	// X
	if (Sphere.GetPosition().x < m_Min.x)
	{
		a = Sphere.GetPosition().x - m_Min.x;
		d += a * a;
	}
	else if (Sphere.GetPosition().x > m_Max.x)
	{
		a = Sphere.GetPosition().x - m_Max.x;
		d += a * a;
	}

	// Y
	if (Sphere.GetPosition().y < m_Min.y)
	{
		a = Sphere.GetPosition().y - m_Min.y;
		d += a * a;
	}
	else if (Sphere.GetPosition().y > m_Max.y)
	{
		a = Sphere.GetPosition().y - m_Max.y;
		d += a * a;
	}

	// Z
	if (Sphere.GetPosition().z < m_Min.z)
	{
		a = Sphere.GetPosition().z - m_Min.z;
		d += a * a;
	}
	else if (Sphere.GetPosition().z > m_Max.z)
	{
		a = Sphere.GetPosition().z - m_Max.z;
		d += a * a;
	}

	fp32 r = Sphere.GetRadius();

	return d <= r*r;
}

// ----------------------------------------------------------------
// Name:		Render
// Description: None
// ----------------------------------------------------------------
void CAABB::Render() const
{
	vec3 aVertices[8];
	const uint16 aIndices[] = {
		0,1, 1,2, 2,3, 3,0,
		4,5, 5,6, 6,7, 7,4,
		0,4, 1,5, 2,6, 3,7
	};

	GetCornerPoints(aVertices);

	CVertexArray vb;

	vb.SetMode(CVertexArray::MODE_INDEXED);
	vb.SetPrimitive(CVertexArray::PRIMITIVE_LINES);
	vb.SetVertexArray((const fp32 *)aVertices, 3);
	vb.SetIndexArray(aIndices, sizeof aIndices / sizeof *aIndices);
	vb.RenderNoAttributes();
}

// ----------------------------------------------------------------
// Name:		GetCornerPoints
// Description: None
// ----------------------------------------------------------------
void CAABB::GetCornerPoints(vec3 aPoints[8]) const
{
	aPoints[0] = vec3(m_Min.x, m_Min.y, m_Min.z);
	aPoints[1] = vec3(m_Max.x, m_Min.y, m_Min.z);
	aPoints[2] = vec3(m_Max.x, m_Min.y, m_Max.z);
	aPoints[3] = vec3(m_Min.x, m_Min.y, m_Max.z);
	aPoints[4] = vec3(m_Min.x, m_Max.y, m_Min.z);
	aPoints[5] = vec3(m_Max.x, m_Max.y, m_Min.z);
	aPoints[6] = vec3(m_Max.x, m_Max.y, m_Max.z);
	aPoints[7] = vec3(m_Min.x, m_Max.y, m_Max.z);
}