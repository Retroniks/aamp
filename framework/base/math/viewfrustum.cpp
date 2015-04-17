// ----------------------------------------------------------------
// File: viewfrustum.cpp
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#include <framework/base/math/mat4.h>
#include <framework/base/math/boundbox.h>
#include "viewfrustum.h"

// ----------------------------------------------------------------
// Function:	FViewFrustum
// Description: N/A
// ----------------------------------------------------------------
FViewFrustum::FViewFrustum()
{
	m_nPlanes = 0;
}

// ----------------------------------------------------------------
// Function:	Extract
// Description: N/A
// ----------------------------------------------------------------
void FViewFrustum::Extract(const FMatrix4& VPMat, const vec3& ViewOrigin, bool bNear, bool bFar)
{
	const fp32* pVPMat = VPMat.GetPtr();

	ClearPlanes();

	AddPlane(FPlane<fp32>(pVPMat[3] - pVPMat[0], pVPMat[7] - pVPMat[4], pVPMat[11] - pVPMat[8], pVPMat[15] - pVPMat[12]), PLANETAG_SIDE); // Right
	AddPlane(FPlane<fp32>(pVPMat[3] + pVPMat[0], pVPMat[7] + pVPMat[4], pVPMat[11] + pVPMat[8], pVPMat[15] + pVPMat[12]), PLANETAG_SIDE); // Left
	AddPlane(FPlane<fp32>(pVPMat[3] + pVPMat[1], pVPMat[7] + pVPMat[5], pVPMat[11] + pVPMat[9], pVPMat[15] + pVPMat[13]), PLANETAG_SIDE); // Bottom
	AddPlane(FPlane<fp32>(pVPMat[3] - pVPMat[1], pVPMat[7] - pVPMat[5], pVPMat[11] - pVPMat[9], pVPMat[15] - pVPMat[13]), PLANETAG_SIDE); // Top

	if (bNear)
		AddPlane(FPlane<fp32>(pVPMat[3] + pVPMat[2], pVPMat[7] + pVPMat[6], pVPMat[11] + pVPMat[10], pVPMat[15] + pVPMat[14]), PLANETAG_NEAR); // Near
	if (bFar)
		AddPlane(FPlane<fp32>(pVPMat[3] - pVPMat[2], pVPMat[7] - pVPMat[6], pVPMat[11] - pVPMat[10], pVPMat[15] - pVPMat[14]), PLANETAG_FAR); // Far

	m_ViewOrigin = ViewOrigin;
}

// ----------------------------------------------------------------
// Function:	OverlapsPoint
// Description: N/A
// ----------------------------------------------------------------
bool FViewFrustum::OverlapsPoint(const vec3& Point) const
{
	for (int i = 0; i < m_nPlanes; i++)
	{
		if (m_Planes[i].GetDistanceTo(Point) < 0)
			return false;
	}

	return true;
}

// ----------------------------------------------------------------
// Function:	OverlapsPointCloud
// Description: N/A
// ----------------------------------------------------------------
bool FViewFrustum::OverlapsPointCloud(const vec3* pPoints, int nPoints) const
{
	for (int i = 0; i < m_nPlanes; i++)
	{
		bool bPointCloudBehindPlane = true;

		for (int j = 0; j < nPoints; j++)
		{
			if (m_Planes[i].GetDistanceTo(pPoints[j]) >= 0)
			{
				bPointCloudBehindPlane = false;
				break;
			}
		}

		if (bPointCloudBehindPlane)
			return false;
	}

	return true;
}

// ----------------------------------------------------------------
// Function:	OverlapsSphere
// Description: N/A
// ----------------------------------------------------------------
bool FViewFrustum::OverlapsSphere(const vec3& Center, fp32 Radius) const
{
	for (int i = 0; i < m_nPlanes; i++)
	{
		if (m_Planes[i].GetDistanceTo(Center) < -Radius)
			return false;
	}

	return true;
}

// ----------------------------------------------------------------
// Function:	OverlapsBoundBox
// Description: N/A
// ----------------------------------------------------------------
bool FViewFrustum::OverlapsBoundBox(const FBoundBox& BoundBox) const
{
	vec3 v[8];
	BoundBox.GetCorners(v);

	for (int i = 0; i < m_nPlanes; i++)
	{
		if (m_Planes[i].GetDistanceTo(v[0]) >= 0) continue;
		if (m_Planes[i].GetDistanceTo(v[1]) >= 0) continue;
		if (m_Planes[i].GetDistanceTo(v[2]) >= 0) continue;
		if (m_Planes[i].GetDistanceTo(v[3]) >= 0) continue;
		if (m_Planes[i].GetDistanceTo(v[4]) >= 0) continue;
		if (m_Planes[i].GetDistanceTo(v[5]) >= 0) continue;
		if (m_Planes[i].GetDistanceTo(v[6]) >= 0) continue;
		if (m_Planes[i].GetDistanceTo(v[7]) >= 0) continue;
		return false;
	}

	return true;
}

// ----------------------------------------------------------------
// Function:	AddPlane
// Description: N/A
// ----------------------------------------------------------------
void FViewFrustum::AddPlane(const FPlane<fp32>& Plane, LPlaneTag PlaneType)
{
	F_ASSERT(m_nPlanes < MAX_PLANES);
	m_Planes[m_nPlanes] = Plane;
	m_PlaneTypes[m_nPlanes] = PlaneType;
	m_nPlanes++;
}

// ----------------------------------------------------------------
// Function:	ClearPlanes
// Description: N/A
// ----------------------------------------------------------------
void FViewFrustum::ClearPlanes()
{
	m_nPlanes = 0;
}

// ----------------------------------------------------------------
// Function:	GetFarPlane
// Description: N/A
// ----------------------------------------------------------------
const FPlane<fp32>* FViewFrustum::GetFarPlane() const
{
	for (int i = m_nPlanes; i--;)
		if (m_PlaneTypes[i] == PLANETAG_FAR)
			return m_Planes+i;

	return nullptr;
}

// ----------------------------------------------------------------
// Function:	GetNearPlane
// Description: N/A
// ----------------------------------------------------------------
const FPlane<fp32>* FViewFrustum::GetNearPlane() const
{
	for (int i = m_nPlanes; i--;)
		if (m_PlaneTypes[i] == PLANETAG_NEAR)
			return m_Planes+i;

	return nullptr;
}
