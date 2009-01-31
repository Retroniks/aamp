// ----------------------------------------------------------------
// File: frustum.cpp
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#include <framework/math/mat4.h>
#include <framework/math/aabb.h>
#include "graphicsdevice.h"
#include "frustum.h"

using namespace NFramework;

// ----------------------------------------------------------------
// Name:		None
// Description: None
// ----------------------------------------------------------------
CFrustum::CFrustum()
{
	m_IgnoreFlags = 0;
}

// ----------------------------------------------------------------
// Name:		Extract
// Description: None
// ----------------------------------------------------------------
void CFrustum::Extract(const mat4 &MVP)
{
	const fp32 *mvp = MVP.GetPointer();

	// Extract planes
	m_Planes[PLANE_RIGHT]	= CPlane(mvp[3] - mvp[0], mvp[7] - mvp[4], mvp[11] - mvp[8], mvp[15] - mvp[12]);
	m_Planes[PLANE_LEFT]	= CPlane(mvp[3] + mvp[0], mvp[7] + mvp[4], mvp[11] + mvp[8], mvp[15] + mvp[12]);
	m_Planes[PLANE_BOTTOM]	= CPlane(mvp[3] + mvp[1], mvp[7] + mvp[5], mvp[11] + mvp[9], mvp[15] + mvp[13]);
	m_Planes[PLANE_TOP]		= CPlane(mvp[3] - mvp[1], mvp[7] - mvp[5], mvp[11] - mvp[9], mvp[15] - mvp[13]);

	if (!(m_IgnoreFlags & IGNORE_FAR_PLANE))
		m_Planes[PLANE_FAR] = CPlane(mvp[3] - mvp[2], mvp[7] - mvp[6], mvp[11] - mvp[10], mvp[15] - mvp[14]);

	if (!(m_IgnoreFlags & IGNORE_NEAR_PLANE))
		m_Planes[PLANE_NEAR] = CPlane(mvp[3] + mvp[2], mvp[7] + mvp[6], mvp[11] + mvp[10], mvp[15] + mvp[14]);
}

// ----------------------------------------------------------------
// Name:		ExtractFromOpenGL
// Description: None
// ----------------------------------------------------------------
void CFrustum::ExtractFromOpenGL()
{
	static fp32 ModelviewMatrix[16];
	static fp32 ProjectionMatrix[16];

	NGraphicsKit::GetModelviewMatrix(ModelviewMatrix);
	NGraphicsKit::GetProjectionMatrix(ProjectionMatrix);

	Extract( mat4(ProjectionMatrix) * mat4(ModelviewMatrix) );
}

// ----------------------------------------------------------------
// Name:		OverlapsPoint
// Description: None
// ----------------------------------------------------------------
bool CFrustum::OverlapsPoint(const vec3 &Point) const
{
	for (int i = 0; i < 6; i++)
	{
		if (IgnorePlane(i))
			continue;

		if (m_Planes[i].GetDistance(Point) <= 0)
			return false;
	}

	return true;
}

// ----------------------------------------------------------------
// Name:		OverlapsSphere
// Description: None
// ----------------------------------------------------------------
bool CFrustum::OverlapsSphere(const vec3 &Center, fp32 Radius) const
{
	for (int i = 0; i < 6; i++)
	{
		if (IgnorePlane(i))
			continue;

		if (m_Planes[i].GetDistance(Center) <= -Radius)
			return false;
	}

	return true;
}

// ----------------------------------------------------------------
// Name:		OverlapsAABB
// Description: None
// ----------------------------------------------------------------
bool CFrustum::OverlapsAABB(const CAABB &AABB) const
{
	vec3 v[8];
	AABB.GetCornerPoints(v);

	for (int i = 0; i < 6; i++)
	{
		if (IgnorePlane(i))
			continue;

		if (m_Planes[i].GetDistance(v[0]) > 0) continue;
		if (m_Planes[i].GetDistance(v[1]) > 0) continue;
		if (m_Planes[i].GetDistance(v[2]) > 0) continue;
		if (m_Planes[i].GetDistance(v[3]) > 0) continue;
		if (m_Planes[i].GetDistance(v[4]) > 0) continue;
		if (m_Planes[i].GetDistance(v[5]) > 0) continue;
		if (m_Planes[i].GetDistance(v[6]) > 0) continue;
		if (m_Planes[i].GetDistance(v[7]) > 0) continue;
		return false;
	}

	return true;
}

// ----------------------------------------------------------------
// Name:		IgnorePlane
// Description: None
// ----------------------------------------------------------------
bool NFramework::CFrustum::IgnorePlane(int i) const
{
	if (m_IgnoreFlags)
	{
		if ((i == PLANE_NEAR && (m_IgnoreFlags & IGNORE_NEAR_PLANE)) ||
			(i == PLANE_FAR && (m_IgnoreFlags & IGNORE_FAR_PLANE)))
			return true;
	}

	return false;
}
