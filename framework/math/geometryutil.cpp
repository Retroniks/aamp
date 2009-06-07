// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// File: geometryutil.cpp
//
// Copyright (C) Markus Buretorp
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

#include "geometryutil.h"

namespace NFramework
{
	void TangentSpace_Compute(int nIndices, int nVertices, const uint16 *pIndices, const vec3 *pVertices, const vec3 *pNormals, const vec2 *pUVs, vec4 *pTangents);
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Name:		TangentSpace_Compute
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void NFramework::TangentSpace_Compute(int nIndices, int nVertices, const uint16 *pIndices, const vec3 *pVertices, const vec3 *pNormals, const vec2 *pUVs, vec4 *pTangents)
{
	int nTriangles = nIndices / 3;

	TArray<vec3> TangentsU;
	TArray<vec3> TangentsV;
	TArray<vec3> DirsU;
	TArray<vec3> DirsV;
	TArray<int8> Handedness;

	DirsU.SetSize(nTriangles);
	DirsV.SetSize(nTriangles);
	Handedness.SetSize(nTriangles);
	TangentsU.SetSize(nVertices);
	TangentsV.SetSize(nVertices);

	// Compute U-dir and V-dir for each polygon
	for (int i = 0; i < nTriangles; i++)
	{
		int i0 = pIndices[i*3+0];
		int i1 = pIndices[i*3+1];
		int i2 = pIndices[i*3+2];

		const vec3 &v0 = pVertices[i0];
		const vec3 &v1 = pVertices[i1];
		const vec3 &v2 = pVertices[i2];

		const vec2 &uv0 = pUVs[i0];
		const vec2 &uv1 = pUVs[i0];
		const vec2 &uv2 = pUVs[i0];

		fp64 x0 = v1.x - v0.x;
		fp64 x1 = v2.x - v0.x;
		fp64 y0 = v1.y - v0.y;
		fp64 y1 = v2.y - v0.y;
		fp64 z0 = v1.z - v0.z;
		fp64 z1 = v2.z - v0.z;

		fp64 s0 = uv1.x - uv0.x;
		fp64 s1 = uv2.x - uv0.x;
		fp64 t0 = uv1.y - uv0.y;
		fp64 t1 = uv2.y - uv0.y;

		fp64 n = s0 * t1 - s1 * t0;

		if (n == 0.0)
		{
			//F_TRACE("Warning: Illegal UV mapping found when computing tangent space\n");

			DirsU[i] = vec3(0, 0, 0);
			DirsV[i] = vec3(0, 0, 0);
			Handedness[i] = 1;
		}
		else
		{
			fp64 r = 1.0 / n;

			vec3 TriNormal = TGeometryUtil<fp32>::Polygon_ComputeNormal(v0, v1, v2);

			DirsU[i] = vec3(fp32((t1 * x0 - t0 * x1) * r), fp32((t1 * y0 - t0 * y1) * r), fp32((t1 * z0 - t0 * z1) * r));
			DirsV[i] = vec3(fp32((s0 * x1 - s1 * x0) * r), fp32((s0 * y1 - s1 * y0) * r), fp32((s0 * z1 - s1 * z0) * r));
			Handedness[i] = Dot(Cross(TriNormal, DirsU[i]), DirsV[i]) < 0.0f ? -1 : 1;
		}
	}

	// Compute U-tangent and V-tangent for each vertex
	for (int i = 0; i < nTriangles; i++)
	{
		int i0 = pIndices[i*3+0];
		int i1 = pIndices[i*3+1];
		int i2 = pIndices[i*3+2];

		TangentsU[i0] += DirsU[i];
		TangentsU[i1] += DirsU[i];
		TangentsU[i2] += DirsU[i];

		TangentsV[i0] += DirsV[i];
		TangentsV[i1] += DirsV[i];
		TangentsV[i2] += DirsV[i];
	}

	// Compute orthonormalized tangent vector
	for (int i = 0; i < nVertices; i++)
	{
		const vec3 &Normal = pNormals[i];
		const vec3 &uTangent = TangentsU[i];

		if (Normal.GetSquareLength() > 0 && uTangent.GetSquareLength() > 0)
		{
			vec3 Tangent = Normalize(uTangent - Normal * Dot(Normal, uTangent)); // Gram-Schmidt orthogonalize
			float Handedness = Dot(Cross(Normal, uTangent), TangentsV[i]) < 0.0f ? -1.0f : 1.0f;

			F_ASSERT(Abs(Dot(Normal, Tangent)) < 0.001f);

			pTangents[i] = vec4(Tangent.x, Tangent.y, Tangent.z, Handedness);
		}
		else
		{
			//pNormals[i] = vec3(0, 1, 0);
			pTangents[i] = vec4(1, 0, 0, 1);

			//F_TRACE("Warning: Invalid tangent space computed for vertex\n");
		}
	}
}
