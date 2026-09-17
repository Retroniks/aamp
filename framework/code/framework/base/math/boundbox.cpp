// ----------------------------------------------------------------
// File: boundbox.cpp
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#include <framework/base/cpu/numericlimits.h>
#include "linesegment.h"
#include "triangle.h"
#include "sphere.h"
#include "boundbox.h"

// ----------------------------------------------------------------
// Function:	FBoundBox
// Description:	N/A
// ----------------------------------------------------------------
FBoundBox::FBoundBox()
{
	Invalidate();
}

// ----------------------------------------------------------------
// Function:	FBoundBox
// Description:	N/A
// ----------------------------------------------------------------
FBoundBox::FBoundBox(const vec3* pP, int nP)
{
	Invalidate();
	Union(pP, nP);
}

// ----------------------------------------------------------------
// Function:	FBoundBox
// Description:	N/A
// ----------------------------------------------------------------
FBoundBox::FBoundBox(const vec3& Min, const vec3& Max) : m_Min(Min), m_Max(Max)
{
}

// ----------------------------------------------------------------
// Function:	Invalidate
// Description:	N/A
// ----------------------------------------------------------------
void FBoundBox::Invalidate()
{
	m_Min = vec3( FNumericLimits<float32>::GetMax() );
	m_Max = vec3( FNumericLimits<float32>::GetMin() );
}

// ----------------------------------------------------------------
// Function:	Enlarge
// Description:	N/A
// ----------------------------------------------------------------
void FBoundBox::Enlarge(float32 Amount)
{
	m_Min -= vec3(Amount);
	m_Max += vec3(Amount);
}

// ----------------------------------------------------------------
// Function:	Union
// Description:	N/A
// ----------------------------------------------------------------
void FBoundBox::Union(const vec3& P)
{
	if (m_Min.x > P.x)
		m_Min.x = P.x;
	if (m_Min.y > P.y)
		m_Min.y = P.y;
	if (m_Min.z > P.z)
		m_Min.z = P.z;

	if (m_Max.x < P.x)
		m_Max.x = P.x;
	if (m_Max.y < P.y)
		m_Max.y = P.y;
	if (m_Max.z < P.z)
		m_Max.z = P.z;
}

// ----------------------------------------------------------------
// Function:	Union
// Description:	N/A
// ----------------------------------------------------------------
void FBoundBox::Union(const vec3* pP, int nP)
{
	for (int i = nP; i--;)
	{
		const vec3& P = pP[i];

		if (m_Min.x > P.x)
			m_Min.x = P.x;
		if (m_Min.y > P.y)
			m_Min.y = P.y;
		if (m_Min.z > P.z)
			m_Min.z = P.z;

		if (m_Max.x < P.x)
			m_Max.x = P.x;
		if (m_Max.y < P.y)
			m_Max.y = P.y;
		if (m_Max.z < P.z)
			m_Max.z = P.z;
	}
}

// ----------------------------------------------------------------
// Function:	Union
// Description:	N/A
// ----------------------------------------------------------------
void FBoundBox::Union(const FBoundBox& a)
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
}

// ----------------------------------------------------------------
// Function:	Translate
// Description:	N/A
// ----------------------------------------------------------------
void FBoundBox::Translate(const vec3& d)
{
	m_Min += d;
	m_Max += d;
}

// ----------------------------------------------------------------
// Function:	OverlapsPoint
// Description:	N/A
// ----------------------------------------------------------------
bool FBoundBox::OverlapsPoint(const vec3& Point) const
{
	return	Point.x >= m_Min.x && Point.x < m_Max.x &&
			Point.y >= m_Min.y && Point.y < m_Max.y &&
			Point.z >= m_Min.z && Point.z < m_Max.z;
}

#if 0
// ----------------------------------------------------------------
// Function:	OverlapsTriangle
// Description:	N/A
// ----------------------------------------------------------------
bool FBoundBox::OverlapsTriangle(const FTriangle& Triangle) const
{
	/*======================== X-tests ========================*/
#define AXISTEST_X01(a,  b,  fa,  fb)									\
		p0 = a*v0.y - b*v0.z;											\
		p2 = a*v2.y - b*v2.z;											\
		if (p0 < p2) { Min_=p0; Max_=p2; } else { Min_=p2; Max_=p0; }	\
		rad = fa * Extent.y + fb * Extent.z;							\
		if (Min_ > rad || Max_ < -rad) return 0;

#define AXISTEST_X2(a,  b,  fa,  fb)									\
		p0 = a*v0.y - b*v0.z;											\
		p1 = a*v1.y - b*v1.z;											\
		if (p0 < p1) { Min_=p0; Max_=p1; } else { Min_=p1; Max_=p0; }	\
		rad = fa * Extent.y + fb * Extent.z;							\
		if (Min_ > rad || Max_ < -rad) return 0;

	/*======================== Y-tests ========================*/
#define AXISTEST_Y02(a,  b,  fa,  fb)									\
		p0 = -a*v0.x + b*v0.z;											\
		p2 = -a*v2.x + b*v2.z;											\
		if (p0 < p2) { Min_=p0; Max_=p2; } else { Min_=p2; Max_=p0; }	\
		rad = fa * Extent.x + fb * Extent.z;							\
		if ( Min_ > rad || Max_ < -rad) return 0;

#define AXISTEST_Y1(a,  b,  fa,  fb)									\
		p0 = -a*v0.x + b*v0.z;											\
		p1 = -a*v1.x + b*v1.z;											\
		if (p0 < p1) { Min_=p0; Max_=p1; } else { Min_=p1; Max_=p0; }	\
		rad = fa * Extent.x + fb * Extent.z;							\
		if (Min_ > rad || Max_ < -rad) return 0;

	/*======================== Z-tests ========================*/
#define AXISTEST_Z12(a,  b,  fa,  fb)									\
		p1 = a*v1.x - b*v1.y;											\
		p2 = a*v2.x - b*v2.y;											\
		if (p2 < p1) { Min_=p2; Max_=p1; } else { Min_=p1; Max_=p2; }	\
		rad = fa * Extent.x + fb * Extent.y;							\
		if (Min_ > rad || Max_ < -rad) return 0;

#define AXISTEST_Z0(a,  b,  fa,  fb)									\
		p0 = a*v0.x - b*v0.y;											\
		p1 = a*v1.x - b*v1.y;											\
		if (p0 < p1) { Min_=p0; Max_=p1; } else { Min_=p1; Max_=p0; }	\
		rad = fa * Extent.x + fb * Extent.y;							\
		if (Min_ > rad || Max_ < -rad) return 0;

	vec3 v0, v1, v2;
	vec3 e0, e1, e2;

	vec3 Center = GetCenter();
	vec3 Extent = GetExtent();

	float32 Min_, Max_, p0, p1, p2, rad, fex, fey, fez;

	v0 = Triangle.GetVertex(0) - Center;
	v1 = Triangle.GetVertex(1) - Center;
	v2 = Triangle.GetVertex(2) - Center;

	e0 = v1 - v0;
	e1 = v2 - v1;
	e2 = v0 - v2;

	/* Bullet 3:  */
	/*  test the 9 tests first (this was faster) */
	fex = FMath::Abs(e0.x);
	fey = FMath::Abs(e0.y);
	fez = FMath::Abs(e0.z);
	AXISTEST_X01(e0.z,  e0.y,  fez,  fey);
	AXISTEST_Y02(e0.z,  e0.x,  fez,  fex);
	AXISTEST_Z12(e0.y,  e0.x,  fey,  fex);

	fex = FMath::Abs(e1.x);
	fey = FMath::Abs(e1.y);
	fez = FMath::Abs(e1.z);
	AXISTEST_X01(e1.z,  e1.y,  fez,  fey);
	AXISTEST_Y02(e1.z,  e1.x,  fez,  fex);
	AXISTEST_Z0(e1.y,  e1.x,  fey,  fex);

	fex = FMath::Abs(e2.x);
	fey = FMath::Abs(e2.y);
	fez = FMath::Abs(e2.z);
	AXISTEST_X2(e2.z,  e2.y,  fez,  fey);
	AXISTEST_Y1(e2.z,  e2.x,  fez,  fex);
	AXISTEST_Z12(e2.y,  e2.x,  fey,  fex);

	// 1.

	// Test in X-direction
	Min_ = FMin(v0.x, FMin(v1.x, v2.x));
	Max_ = FMax(v0.x, FMax(v1.x, v2.x));

	if (Min_ > Extent.x || Max_ < -Extent.x)
		return false;

	// Test in Y-direction
	Min_ = FMin(v0.y, FMin(v1.y, v2.y));
	Max_ = FMax(v0.y, FMax(v1.y, v2.y));

	if (Min_ > Extent.y || Max_ < -Extent.y)
		return false;

	// Test in Z-direction
	Min_ = FMin(v0.z, FMin(v1.z, v2.z));
	Max_ = FMax(v0.z, FMax(v1.z, v2.z));

	if (Min_ > Extent.z || Max_ < -Extent.z)
		return false;

	// 2. Plane Intersection?
	vec3 Normal = Triangle.GetPlane().GetNormal();
	float32 D = -Dot(Normal, v0);  // Plane eq: normal.x + d = 0

	vec3 VMin, VMax;

	if (Normal.x > 0.0f)
	{
		VMin.x = -Extent.x;
		VMax.x =  Extent.x;
	}
	else
	{
		VMin.x =  Extent.x;
		VMax.x = -Extent.x;
	}

	if (Normal.y > 0.0f)
	{
		VMin.y = -Extent.y;
		VMax.y =  Extent.y;
	}
	else
	{
		VMin.y =  Extent.y;
		VMax.y = -Extent.y;
	}

	if (Normal.z > 0.0f)
	{
		VMin.z = -Extent.z;
		VMax.z =  Extent.z;
	}
	else
	{
		VMin.z =  Extent.z;
		VMax.z = -Extent.z;
	}

	if (Dot(Normal, VMin) + D > 0.0f)
		return false;

	if (Dot(Normal, VMax) + D >= 0.0f)
		return true;

	return false;
}
#endif

// ----------------------------------------------------------------
// Function:	OverlapsBoundBox
// Description:	N/A
// ----------------------------------------------------------------
bool FBoundBox::OverlapsBoundBox(const FBoundBox& BoundBox) const
{
	return	m_Max.x > BoundBox.m_Min.x && m_Min.x < BoundBox.m_Max.x &&
			m_Max.y > BoundBox.m_Min.y && m_Min.y < BoundBox.m_Max.y &&
			m_Max.z > BoundBox.m_Min.z && m_Min.z < BoundBox.m_Max.z;
}

// ----------------------------------------------------------------
// Function:	OverlapsSphere
// Description:	Arvo's Algorithm
// ----------------------------------------------------------------
bool FBoundBox::OverlapsSphere(const FSphere& Sphere) const
{
	float32 d = 0, a;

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

	float32 r = Sphere.GetRadius();

	return d <= r*r;
}

// ----------------------------------------------------------------
// Function:	EnclosesBoundBox
// Description:	N/A
// ----------------------------------------------------------------
bool FBoundBox::EnclosesBoundBox(const FBoundBox& BoundBox) const
{
	return	m_Min.x <= BoundBox.m_Min.x && m_Max.x >= BoundBox.m_Max.x &&
			m_Min.y <= BoundBox.m_Min.y && m_Max.y >= BoundBox.m_Max.y &&
			m_Min.z <= BoundBox.m_Min.z && m_Max.z >= BoundBox.m_Max.z;
}

// ----------------------------------------------------------------
// Function:	GetCorners
// Description:	N/A
// ----------------------------------------------------------------
void FBoundBox::GetCorners(vec3 pPoints[8]) const
{
	pPoints[0] = vec3(m_Min.x, m_Min.y, m_Min.z);
	pPoints[1] = vec3(m_Max.x, m_Min.y, m_Min.z);
	pPoints[2] = vec3(m_Max.x, m_Min.y, m_Max.z);
	pPoints[3] = vec3(m_Min.x, m_Min.y, m_Max.z);
	pPoints[4] = vec3(m_Min.x, m_Max.y, m_Min.z);
	pPoints[5] = vec3(m_Max.x, m_Max.y, m_Min.z);
	pPoints[6] = vec3(m_Max.x, m_Max.y, m_Max.z);
	pPoints[7] = vec3(m_Min.x, m_Max.y, m_Max.z);
}

// ----------------------------------------------------------------
// Function:	GetTransformed
// Description:	N/A
// ----------------------------------------------------------------
FBoundBox FBoundBox::GetTransformed(const mat4& M) const
{
	vec3 pP[8];

	GetCorners(pP);

	for (int i = 8; i--;)
		pP[i] = M * pP[i];

	return FBoundBox(pP, 8);
}
