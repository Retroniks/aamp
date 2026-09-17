// ----------------------------------------------------------------
// File: viewfrustum.cpp
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#include <framework/base/math/mat4.h>
#include <framework/base/math/boundbox.h>
#include "viewfrustum.h"

// ----------------------------------------------------------------
// Function:	Extract
// Description:	N/A
// ----------------------------------------------------------------
void FViewFrustum::Extract(const mat4& ViewProjection, const vec3& ViewOrigin)
{
	const float32* pVP = ViewProjection.GetPtr();

	Clear();
	AddPlane(FPlane<float32>(pVP[3] - pVP[0], pVP[7] - pVP[4], pVP[11] - pVP[8], pVP[15] - pVP[12]), PLANETAG_SIDE); // Right
	AddPlane(FPlane<float32>(pVP[3] + pVP[0], pVP[7] + pVP[4], pVP[11] + pVP[8], pVP[15] + pVP[12]), PLANETAG_SIDE); // Left
	AddPlane(FPlane<float32>(pVP[3] + pVP[1], pVP[7] + pVP[5], pVP[11] + pVP[9], pVP[15] + pVP[13]), PLANETAG_SIDE); // Bottom
	AddPlane(FPlane<float32>(pVP[3] - pVP[1], pVP[7] - pVP[5], pVP[11] - pVP[9], pVP[15] - pVP[13]), PLANETAG_SIDE); // Top
	AddPlane(FPlane<float32>(pVP[3] - pVP[2], pVP[7] - pVP[6], pVP[11] - pVP[10], pVP[15] - pVP[14]), PLANETAG_FAR); // Far
	AddPlane(FPlane<float32>(pVP[3] + pVP[2], pVP[7] + pVP[6], pVP[11] + pVP[10], pVP[15] + pVP[14]), PLANETAG_NEAR); // Near

	m_NearPlaneViewOrigin = m_Planes.GetLast().ProjectPoint(ViewOrigin);
}

// ----------------------------------------------------------------
// Function:	OverlapsPoint
// Description:	N/A
// ----------------------------------------------------------------
bool FViewFrustum::OverlapsPoint(const vec3& Point) const
{
	for (int i = 0; i < m_Planes.GetNum(); i++)
	{
		if (m_Planes[i].GetDistanceTo(Point) < 0)
			return false;
	}

	return true;
}

// ----------------------------------------------------------------
// Function:	OverlapsPointCloud
// Description:	N/A
// ----------------------------------------------------------------
bool FViewFrustum::OverlapsPointCloud(const vec3* pPoints, int nPoints) const
{
	for (int i = 0; i < m_Planes.GetNum(); i++)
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
// Description:	N/A
// ----------------------------------------------------------------
bool FViewFrustum::OverlapsSphere(const vec3& Center, float32 Radius) const
{
	for (int i = 0; i < m_Planes.GetNum(); i++)
	{
		if (m_Planes[i].GetDistanceTo(Center) < -Radius)
			return false;
	}

	return true;
}

// ----------------------------------------------------------------
// Function:	OverlapsBoundBox
// Description:	N/A
// ----------------------------------------------------------------
bool FViewFrustum::OverlapsBoundBox(const FBoundBox& BoundBox) const
{
	vec3 v[8];
	BoundBox.GetCorners(v);

	for (int i = 0; i < m_Planes.GetNum(); i++)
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
// Function:	Clear
// Description:	N/A
// ----------------------------------------------------------------
void FViewFrustum::Clear()
{
	m_Planes.Clear();
	m_PlaneTags.Clear();
}

// ----------------------------------------------------------------
// Function:	Clear
// Description:	N/A
// ----------------------------------------------------------------
void FViewFrustum::Clear(LPlaneTag Tag)
{
	for (int i = m_Planes.GetNum(); i--;)
	{
		if (m_PlaneTags[i] == Tag)
		{
			m_Planes.RemoveAtSwap(i);
			m_PlaneTags.RemoveAtSwap(i);
		}
	}
}

// ----------------------------------------------------------------
// Function:	AddPlane
// Description:	N/A
// ----------------------------------------------------------------
void FViewFrustum::AddPlane(const FPlane<float32>& Plane, LPlaneTag PlaneType)
{
	F_ASSERT(m_Planes.GetNum() < MAX_PLANES);
	m_Planes.PushBack(Plane);
	m_PlaneTags.PushBack(PlaneType);
}
