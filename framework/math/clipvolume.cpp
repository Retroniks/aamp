// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// File: clipvolume.cpp
//
// Copyright (C) Markus Buretorp
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

#include <framework/math/mat4.h>
#include <framework/math/aabb.h>
#include "clipvolume.h"

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	FClipVolume
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
FClipVolume::FClipVolume()
{
	m_nPlanes = 0;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	Extract
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void FClipVolume::Extract(const mat4 &MVP, const vec3 &Origin, bool bNear, bool bFar)
{
	const fp32 *pMVP = MVP.GetPtr();

	ClearPlanes();

	AddPlane(FPlane(pMVP[3] - pMVP[0], pMVP[7] - pMVP[4], pMVP[11] - pMVP[8], pMVP[15] - pMVP[12]), PLANETAG_SIDE); // Right
	AddPlane(FPlane(pMVP[3] + pMVP[0], pMVP[7] + pMVP[4], pMVP[11] + pMVP[8], pMVP[15] + pMVP[12]), PLANETAG_SIDE); // Left
	AddPlane(FPlane(pMVP[3] + pMVP[1], pMVP[7] + pMVP[5], pMVP[11] + pMVP[9], pMVP[15] + pMVP[13]), PLANETAG_SIDE); // Bottom
	AddPlane(FPlane(pMVP[3] - pMVP[1], pMVP[7] - pMVP[5], pMVP[11] - pMVP[9], pMVP[15] - pMVP[13]), PLANETAG_SIDE); // Top

	if (bNear)
		AddPlane(FPlane(pMVP[3] + pMVP[2], pMVP[7] + pMVP[6], pMVP[11] + pMVP[10], pMVP[15] + pMVP[14]), PLANETAG_NEAR); // Near
	if (bFar)
		AddPlane(FPlane(pMVP[3] - pMVP[2], pMVP[7] - pMVP[6], pMVP[11] - pMVP[10], pMVP[15] - pMVP[14]), PLANETAG_FAR); // Far

	m_ViewPos = Origin;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	OverlapsPoint
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
bool FClipVolume::OverlapsPoint(const vec3 &Point) const
{
	for (int i = 0; i < m_nPlanes; i++)
	{
		if (m_Planes[i].GetDistance(Point) < 0)
			return false;
	}

	return true;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	OverlapsPointCloud
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
bool FClipVolume::OverlapsPointCloud(const vec3 *pPoints, int nPoints) const
{
	for (int i = 0; i < m_nPlanes; i++)
	{
		bool bOutside = true;

		for (int j = 0; j < nPoints; j++)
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

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	OverlapsSphere
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
bool FClipVolume::OverlapsSphere(const vec3 &Center, fp32 Radius) const
{
	for (int i = 0; i < m_nPlanes; i++)
	{
		if (m_Planes[i].GetDistance(Center) < -Radius)
			return false;
	}

	return true;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	OverlapsAABB
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
bool FClipVolume::OverlapsAABB(const CAABB &AABB) const
{
	vec3 v[8];
	AABB.GetPoints(v);

	for (int i = 0; i < m_nPlanes; i++)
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

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	AddPlane
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void FClipVolume::AddPlane(const FPlane &Plane, LPlaneTag PlaneType)
{
	F_ASSERT(m_nPlanes < MAX_PLANES);
	m_Planes[m_nPlanes] = Plane;
	m_PlaneTypes[m_nPlanes] = PlaneType;
	m_nPlanes++;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	ClearPlanes
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void FClipVolume::ClearPlanes()
{
	m_nPlanes = 0;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	GetFarPlane
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
const FPlane* FClipVolume::GetFarPlane() const
{
	for (int i = m_nPlanes; i--;)
		if (m_PlaneTypes[i] == PLANETAG_FAR)
			return m_Planes+i;

	return 0x0;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	GetNearPlane
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
const FPlane* FClipVolume::GetNearPlane() const
{
	for (int i = m_nPlanes; i--;)
		if (m_PlaneTypes[i] == PLANETAG_NEAR)
			return m_Planes+i;

	return 0x0;
}
