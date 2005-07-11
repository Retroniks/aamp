// ----------------------------------------------------------------
// File: frustum.cpp
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#include <foo/base/base.h>
#include <framework/opengl/device.h>
#include "frustum.h"

using namespace NFramework;

// ----------------------------------------------------------------
// Name:		Extract
// Description: None
// ----------------------------------------------------------------
void CFrustum::Extract()
{
	static float clip[16];
	float t;

	const fp32 *ModelviewMatrix  = g_pGLDevice->ModelviewMatrix();
	const fp32 *ProjectionMatrix = g_pGLDevice->ProjectionMatrix();

	// Combine the two matrices (multiply ProjectionMatrixection by model view)
	clip[ 0] = ModelviewMatrix[ 0] * ProjectionMatrix[ 0] + ModelviewMatrix[ 1] * ProjectionMatrix[ 4] + ModelviewMatrix[ 2] * ProjectionMatrix[ 8] + ModelviewMatrix[ 3] * ProjectionMatrix[12];
	clip[ 1] = ModelviewMatrix[ 0] * ProjectionMatrix[ 1] + ModelviewMatrix[ 1] * ProjectionMatrix[ 5] + ModelviewMatrix[ 2] * ProjectionMatrix[ 9] + ModelviewMatrix[ 3] * ProjectionMatrix[13];
	clip[ 2] = ModelviewMatrix[ 0] * ProjectionMatrix[ 2] + ModelviewMatrix[ 1] * ProjectionMatrix[ 6] + ModelviewMatrix[ 2] * ProjectionMatrix[10] + ModelviewMatrix[ 3] * ProjectionMatrix[14];
	clip[ 3] = ModelviewMatrix[ 0] * ProjectionMatrix[ 3] + ModelviewMatrix[ 1] * ProjectionMatrix[ 7] + ModelviewMatrix[ 2] * ProjectionMatrix[11] + ModelviewMatrix[ 3] * ProjectionMatrix[15];

	clip[ 4] = ModelviewMatrix[ 4] * ProjectionMatrix[ 0] + ModelviewMatrix[ 5] * ProjectionMatrix[ 4] + ModelviewMatrix[ 6] * ProjectionMatrix[ 8] + ModelviewMatrix[ 7] * ProjectionMatrix[12];
	clip[ 5] = ModelviewMatrix[ 4] * ProjectionMatrix[ 1] + ModelviewMatrix[ 5] * ProjectionMatrix[ 5] + ModelviewMatrix[ 6] * ProjectionMatrix[ 9] + ModelviewMatrix[ 7] * ProjectionMatrix[13];
	clip[ 6] = ModelviewMatrix[ 4] * ProjectionMatrix[ 2] + ModelviewMatrix[ 5] * ProjectionMatrix[ 6] + ModelviewMatrix[ 6] * ProjectionMatrix[10] + ModelviewMatrix[ 7] * ProjectionMatrix[14];
	clip[ 7] = ModelviewMatrix[ 4] * ProjectionMatrix[ 3] + ModelviewMatrix[ 5] * ProjectionMatrix[ 7] + ModelviewMatrix[ 6] * ProjectionMatrix[11] + ModelviewMatrix[ 7] * ProjectionMatrix[15];

	clip[ 8] = ModelviewMatrix[ 8] * ProjectionMatrix[ 0] + ModelviewMatrix[ 9] * ProjectionMatrix[ 4] + ModelviewMatrix[10] * ProjectionMatrix[ 8] + ModelviewMatrix[11] * ProjectionMatrix[12];
	clip[ 9] = ModelviewMatrix[ 8] * ProjectionMatrix[ 1] + ModelviewMatrix[ 9] * ProjectionMatrix[ 5] + ModelviewMatrix[10] * ProjectionMatrix[ 9] + ModelviewMatrix[11] * ProjectionMatrix[13];
	clip[10] = ModelviewMatrix[ 8] * ProjectionMatrix[ 2] + ModelviewMatrix[ 9] * ProjectionMatrix[ 6] + ModelviewMatrix[10] * ProjectionMatrix[10] + ModelviewMatrix[11] * ProjectionMatrix[14];
	clip[11] = ModelviewMatrix[ 8] * ProjectionMatrix[ 3] + ModelviewMatrix[ 9] * ProjectionMatrix[ 7] + ModelviewMatrix[10] * ProjectionMatrix[11] + ModelviewMatrix[11] * ProjectionMatrix[15];

	clip[12] = ModelviewMatrix[12] * ProjectionMatrix[ 0] + ModelviewMatrix[13] * ProjectionMatrix[ 4] + ModelviewMatrix[14] * ProjectionMatrix[ 8] + ModelviewMatrix[15] * ProjectionMatrix[12];
	clip[13] = ModelviewMatrix[12] * ProjectionMatrix[ 1] + ModelviewMatrix[13] * ProjectionMatrix[ 5] + ModelviewMatrix[14] * ProjectionMatrix[ 9] + ModelviewMatrix[15] * ProjectionMatrix[13];
	clip[14] = ModelviewMatrix[12] * ProjectionMatrix[ 2] + ModelviewMatrix[13] * ProjectionMatrix[ 6] + ModelviewMatrix[14] * ProjectionMatrix[10] + ModelviewMatrix[15] * ProjectionMatrix[14];
	clip[15] = ModelviewMatrix[12] * ProjectionMatrix[ 3] + ModelviewMatrix[13] * ProjectionMatrix[ 7] + ModelviewMatrix[14] * ProjectionMatrix[11] + ModelviewMatrix[15] * ProjectionMatrix[15];

	// Extract the numbers for the RIGHT plane
	m_Frustum[0][0] = clip[ 3] - clip[ 0];
	m_Frustum[0][1] = clip[ 7] - clip[ 4];
	m_Frustum[0][2] = clip[11] - clip[ 8];
	m_Frustum[0][3] = clip[15] - clip[12];

	// Normalize the result
	t = (float)NFoo::sqrt(m_Frustum[0][0] * m_Frustum[0][0] + m_Frustum[0][1] * m_Frustum[0][1] + m_Frustum[0][2] * m_Frustum[0][2] );
	m_Frustum[0][0] /= t;
	m_Frustum[0][1] /= t;
	m_Frustum[0][2] /= t;
	m_Frustum[0][3] /= t;

	// Extract the numbers for the LEFT plane
	m_Frustum[1][0] = clip[ 3] + clip[ 0];
	m_Frustum[1][1] = clip[ 7] + clip[ 4];
	m_Frustum[1][2] = clip[11] + clip[ 8];
	m_Frustum[1][3] = clip[15] + clip[12];

	// Normalize the result
	t = (float)NFoo::sqrt(m_Frustum[1][0] * m_Frustum[1][0] + m_Frustum[1][1] * m_Frustum[1][1] + m_Frustum[1][2] * m_Frustum[1][2] );
	m_Frustum[1][0] /= t;
	m_Frustum[1][1] /= t;
	m_Frustum[1][2] /= t;
	m_Frustum[1][3] /= t;

	// Extract the BOTTOM plane
	m_Frustum[2][0] = clip[ 3] + clip[ 1];
	m_Frustum[2][1] = clip[ 7] + clip[ 5];
	m_Frustum[2][2] = clip[11] + clip[ 9];
	m_Frustum[2][3] = clip[15] + clip[13];

	// Normalize the result
	t = (float)NFoo::sqrt(m_Frustum[2][0] * m_Frustum[2][0] + m_Frustum[2][1] * m_Frustum[2][1] + m_Frustum[2][2] * m_Frustum[2][2] );
	m_Frustum[2][0] /= t;
	m_Frustum[2][1] /= t;
	m_Frustum[2][2] /= t;
	m_Frustum[2][3] /= t;

	// Extract the TOP plane
	m_Frustum[3][0] = clip[ 3] - clip[ 1];
	m_Frustum[3][1] = clip[ 7] - clip[ 5];
	m_Frustum[3][2] = clip[11] - clip[ 9];
	m_Frustum[3][3] = clip[15] - clip[13];

	// Normalize the result
	t = (float)NFoo::sqrt(m_Frustum[3][0] * m_Frustum[3][0] + m_Frustum[3][1] * m_Frustum[3][1] + m_Frustum[3][2] * m_Frustum[3][2] );
	m_Frustum[3][0] /= t;
	m_Frustum[3][1] /= t;
	m_Frustum[3][2] /= t;
	m_Frustum[3][3] /= t;

	// Extract the FAR plane
	m_Frustum[4][0] = clip[ 3] - clip[ 2];
	m_Frustum[4][1] = clip[ 7] - clip[ 6];
	m_Frustum[4][2] = clip[11] - clip[10];
	m_Frustum[4][3] = clip[15] - clip[14];

	// Normalize the result
	t = (float)NFoo::sqrt(m_Frustum[4][0] * m_Frustum[4][0] + m_Frustum[4][1] * m_Frustum[4][1] + m_Frustum[4][2] * m_Frustum[4][2] );
	m_Frustum[4][0] /= t;
	m_Frustum[4][1] /= t;
	m_Frustum[4][2] /= t;
	m_Frustum[4][3] /= t;

	// Extract the NEAR plane
	m_Frustum[5][0] = clip[ 3] + clip[ 2];
	m_Frustum[5][1] = clip[ 7] + clip[ 6];
	m_Frustum[5][2] = clip[11] + clip[10];
	m_Frustum[5][3] = clip[15] + clip[14];

	// Normalize the result
	t = (float)NFoo::sqrt(m_Frustum[5][0] * m_Frustum[5][0] + m_Frustum[5][1] * m_Frustum[5][1] + m_Frustum[5][2] * m_Frustum[5][2] );
	m_Frustum[5][0] /= t;
	m_Frustum[5][1] /= t;
	m_Frustum[5][2] /= t;
	m_Frustum[5][3] /= t;
}

// ----------------------------------------------------------------
// Name:		PointInside
// Description: None
// ----------------------------------------------------------------
bool CFrustum::PointInside(const vec3 &_Point) const
{
	for (int i = 0; i < 6; i++)
		if (m_Frustum[i][0] * _Point.x + m_Frustum[i][1] * _Point.y + m_Frustum[i][2] * _Point.z + m_Frustum[i][3] <= 0)
			return false;

	return true;
}

// ----------------------------------------------------------------
// Name:		SphereInside
// Description: None
// ----------------------------------------------------------------
bool CFrustum::SphereInside(const vec3 &_SphereCenter, fp32 _Radius) const
{
	for (int i = 0; i < 6; i++)
		if (m_Frustum[i][0] * _SphereCenter.x + m_Frustum[i][1] * _SphereCenter.y + m_Frustum[i][2] * _SphereCenter.z + m_Frustum[i][3] <= -_Radius)
			return false;

	return true;
}

// ----------------------------------------------------------------
// Name:		CubeInside
// Description: None
// ----------------------------------------------------------------
bool CFrustum::CubeInside(const vec3 &_CubeCenter, fp32 _Size) const
{
	for (int i = 0; i < 6; i++)
	{
		if (i == 4)
			continue;

		if (m_Frustum[i][0] * (_CubeCenter.x - _Size) + m_Frustum[i][1] * (_CubeCenter.y - _Size) + m_Frustum[i][2] * (_CubeCenter.z - _Size) + m_Frustum[i][3] > 0)
		   continue;

		if (m_Frustum[i][0] * (_CubeCenter.x + _Size) + m_Frustum[i][1] * (_CubeCenter.y - _Size) + m_Frustum[i][2] * (_CubeCenter.z - _Size) + m_Frustum[i][3] > 0)
		   continue;

		if (m_Frustum[i][0] * (_CubeCenter.x - _Size) + m_Frustum[i][1] * (_CubeCenter.y + _Size) + m_Frustum[i][2] * (_CubeCenter.z - _Size) + m_Frustum[i][3] > 0)
		   continue;

		if (m_Frustum[i][0] * (_CubeCenter.x + _Size) + m_Frustum[i][1] * (_CubeCenter.y + _Size) + m_Frustum[i][2] * (_CubeCenter.z - _Size) + m_Frustum[i][3] > 0)
		   continue;

		if (m_Frustum[i][0] * (_CubeCenter.x - _Size) + m_Frustum[i][1] * (_CubeCenter.y - _Size) + m_Frustum[i][2] * (_CubeCenter.z + _Size) + m_Frustum[i][3] > 0)
		   continue;

		if (m_Frustum[i][0] * (_CubeCenter.x + _Size) + m_Frustum[i][1] * (_CubeCenter.y - _Size) + m_Frustum[i][2] * (_CubeCenter.z + _Size) + m_Frustum[i][3] > 0)
		   continue;

		if (m_Frustum[i][0] * (_CubeCenter.x - _Size) + m_Frustum[i][1] * (_CubeCenter.y + _Size) + m_Frustum[i][2] * (_CubeCenter.z + _Size) + m_Frustum[i][3] > 0)
		   continue;

		if (m_Frustum[i][0] * (_CubeCenter.x + _Size) + m_Frustum[i][1] * (_CubeCenter.y + _Size) + m_Frustum[i][2] * (_CubeCenter.z + _Size) + m_Frustum[i][3] > 0)
		   continue;

		return false;
	}

	return true;
}

// ----------------------------------------------------------------
// Name:		BoxInside
// Description: None
// ----------------------------------------------------------------
bool CFrustum::BoxInside(const vec3 &_BoxCenter, const vec3 &_BoxSize) const
{
	fp32 x = _BoxCenter.x - _BoxSize.x;
	fp32 x2 = _BoxCenter.x + _BoxSize.x;
	fp32 y = _BoxCenter.y - _BoxSize.y;
	fp32 y2 = _BoxCenter.y + _BoxSize.y;
	fp32 z = _BoxCenter.z - _BoxSize.z;
	fp32 z2 = _BoxCenter.z + _BoxSize.z;

	for (int i = 0; i < 6; i++)
	{
		if (i == 4)
			continue;

		if(m_Frustum[i][0] * x  + m_Frustum[i][1] * y  + m_Frustum[i][2] * z  + m_Frustum[i][3] > 0)
			continue;

		if(m_Frustum[i][0] * x2 + m_Frustum[i][1] * y  + m_Frustum[i][2] * z  + m_Frustum[i][3] > 0)
			continue;

		if(m_Frustum[i][0] * x  + m_Frustum[i][1] * y2 + m_Frustum[i][2] * z  + m_Frustum[i][3] > 0)
			continue;

		if(m_Frustum[i][0] * x2 + m_Frustum[i][1] * y2 + m_Frustum[i][2] * z  + m_Frustum[i][3] > 0)
			continue;

		if(m_Frustum[i][0] * x  + m_Frustum[i][1] * y  + m_Frustum[i][2] * z2 + m_Frustum[i][3] > 0)
			continue;

		if(m_Frustum[i][0] * x2 + m_Frustum[i][1] * y  + m_Frustum[i][2] * z2 + m_Frustum[i][3] > 0)
			continue;

		if(m_Frustum[i][0] * x  + m_Frustum[i][1] * y2 + m_Frustum[i][2] * z2 + m_Frustum[i][3] > 0)
			continue;

		if(m_Frustum[i][0] * x2 + m_Frustum[i][1] * y2 + m_Frustum[i][2] * z2 + m_Frustum[i][3] > 0)
			continue;

		return false;
	}

	return true;
}

/*
 *
 *	Name:	RectInside
 *	Note:	N/0
 *
 */
/*
bool CFrustum::RectInside(const vec3 &p0,const vec3 &p1,const vec3 &p2,const vec3 &p3)
{
	for (int i = 0; i < 6; i++)
	{
		if (m_Frustum[i][0] * p0.x + m_Frustum[i][1] * p0.y + m_Frustum[i][2] * p0.z + m_Frustum[i][3] > 0)
			continue;

  		if (m_Frustum[i][0] * p1.x + m_Frustum[i][1] * p1.y + m_Frustum[i][2] * p1.z + m_Frustum[i][3] > 0)
			continue;

  		if (m_Frustum[i][0] * p2.x + m_Frustum[i][1] * p2.y + m_Frustum[i][2] * p2.z + m_Frustum[i][3] > 0)
			continue;

  		if (m_Frustum[i][0] * p3.x + m_Frustum[i][1] * p3.y + m_Frustum[i][2] * p3.z + m_Frustum[i][3] > 0)
			continue;

		return false;
	}

	return true;
}
*/
