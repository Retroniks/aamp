// ----------------------------------------------------------------
// File: frustum.cpp
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#include <framework/math/mat4.h>
#include <framework/math/aabb.h>
#include "frustum.h"

using namespace NFramework;

// ----------------------------------------------------------------
// Function:	None
// Description: None
// ----------------------------------------------------------------
CFrustum::CFrustum()
{
	m_NumPlanes = 0;
}

// ----------------------------------------------------------------
// Function:	Extract
// Description: None
// ----------------------------------------------------------------
void CFrustum::Extract(const mat4 &MVP, bool bFar, bool bNear)
{
	const fp32 *mvp = MVP.GetPointer();

	ClearPlanes();

	AddPlane(CPlane(mvp[3] - mvp[0], mvp[7] - mvp[4], mvp[11] - mvp[8], mvp[15] - mvp[12])); // Right
	AddPlane(CPlane(mvp[3] + mvp[0], mvp[7] + mvp[4], mvp[11] + mvp[8], mvp[15] + mvp[12])); // Left
	AddPlane(CPlane(mvp[3] + mvp[1], mvp[7] + mvp[5], mvp[11] + mvp[9], mvp[15] + mvp[13])); // Bottom
	AddPlane(CPlane(mvp[3] - mvp[1], mvp[7] - mvp[5], mvp[11] - mvp[9], mvp[15] - mvp[13])); // Top

	if (bFar)
		AddPlane(CPlane(mvp[3] - mvp[2], mvp[7] - mvp[6], mvp[11] - mvp[10], mvp[15] - mvp[14])); // Far
	if (bNear)
		AddPlane(CPlane(mvp[3] + mvp[2], mvp[7] + mvp[6], mvp[11] + mvp[10], mvp[15] + mvp[14])); // Near
}

// ----------------------------------------------------------------
// Function:	OverlapsPoint
// Description: None
// ----------------------------------------------------------------
bool CFrustum::OverlapsPoint(const vec3 &Point) const
{
	for (int i = 0; i < m_NumPlanes; i++)
	{
		if (m_Planes[i].GetDistance(Point) < 0)
			return false;
	}

	return true;
}

// ----------------------------------------------------------------
// Function:	OverlapsPointSet
// Description: None
// ----------------------------------------------------------------
bool CFrustum::OverlapsPointSet(const vec3 *pPoints, int NumPoints) const
{
	for (int i = 0; i < m_NumPlanes; i++)
	{
		bool bOutside = true;

		for (int j = 0; j < NumPoints; j++)
		{
			if (m_Planes[i].GetDistance(pPoints[j]) >= 0)
			{
				bOutside = false;
				break;
			}
		}

		if (bOutside)
			return false;
	}

	return true;
}

// ----------------------------------------------------------------
// Function:	OverlapsSphere
// Description: None
// ----------------------------------------------------------------
bool CFrustum::OverlapsSphere(const vec3 &Center, fp32 Radius) const
{
	for (int i = 0; i < m_NumPlanes; i++)
	{
		if (m_Planes[i].GetDistance(Center) < -Radius)
			return false;
	}

	return true;
}

// ----------------------------------------------------------------
// Function:	OverlapsAABB
// Description: None
// ----------------------------------------------------------------
bool CFrustum::OverlapsAABB(const CAABB &AABB) const
{
	vec3 v[8];
	AABB.GetCornerPoints(v);

	for (int i = 0; i < m_NumPlanes; i++)
	{
		if (m_Planes[i].GetDistance(v[0]) >= 0) continue;
		if (m_Planes[i].GetDistance(v[1]) >= 0) continue;
		if (m_Planes[i].GetDistance(v[2]) >= 0) continue;
		if (m_Planes[i].GetDistance(v[3]) >= 0) continue;
		if (m_Planes[i].GetDistance(v[4]) >= 0) continue;
		if (m_Planes[i].GetDistance(v[5]) >= 0) continue;
		if (m_Planes[i].GetDistance(v[6]) >= 0) continue;
		if (m_Planes[i].GetDistance(v[7]) >= 0) continue;
		return false;
	}

	return true;
}

// ----------------------------------------------------------------
// Function:	AddPlane
// Description: None
// ----------------------------------------------------------------
void NFramework::CFrustum::AddPlane(const CPlane &Plane)
{
	FW_ASSERT(m_NumPlanes < MAX_PLANES);
	m_Planes[m_NumPlanes++] = Plane;
}

// ----------------------------------------------------------------
// Function:	ClearPlanes
// Description: None
// ----------------------------------------------------------------
void NFramework::CFrustum::ClearPlanes()
{
	m_NumPlanes = 0;
}
