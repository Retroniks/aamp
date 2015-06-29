// ----------------------------------------------------------------
// File: viewfrustum.h
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#pragma once

#include <framework/base/container/array.h>
#include <framework/base/math/vec3.h>
#include <framework/base/math/mat4.h>
#include <framework/base/math/plane.h>

// ----------------------------------------------------------------
// Class:		FViewFrustum
// Description: View frustum
// ----------------------------------------------------------------
class FViewFrustum
{
	enum
	{
		MAX_PLANES = 10
	};

public:
	enum LPlaneTag
	{
		PLANETAG_FAR,
		PLANETAG_NEAR,
		PLANETAG_SIDE
	};

	// Extract frustum from a view-projection matrix and a view origin
	void Extract(const mat4& ViewProjection, const vec3& ViewOrigin);

	// Removes all planes
	void Clear();
	// Removes all planes with the specified tag
	void Clear(LPlaneTag);
	// Add a plane
	void AddPlane(const FPlane<fp32>& Plane, LPlaneTag);

	// Returns true if the specified point is inside the frustum
	bool OverlapsPoint(const vec3& Point) const;
	// Returns true if the specified point cloud is partly inside the frustum
	bool OverlapsPointCloud(const vec3* pPoints, int nPoints) const;
	// Returns true if the specified sphere is partly inside the frustum
	bool OverlapsSphere(const vec3& Center, fp32 Radius) const;
	// Returns true if the specified AABB is partly inside the frustum
	bool OverlapsBoundBox(const class FBoundBox& BoundBox) const;

	// Returns the number of planes
	int GetNumPlanes() const { return m_Planes.GetNum(); }
	// Returns the view origin projected onto the near plane
	const vec3& GetNearPlaneViewOrigin() const { return m_NearPlaneViewOrigin; }
	// Returns the plane with the specified index
	const FPlane<fp32>& GetPlane(int i) const { return m_Planes[i]; }
	// Returns the plane and plane tag with the specified index
	const FPlane<fp32>& GetPlane(int i, LPlaneTag& rType) const { rType = m_PlaneTags[i]; return m_Planes[i]; }

private:
	FArrayInplacePOD<FPlane<fp32>, MAX_PLANES, false> m_Planes;
	FArrayInplacePOD<LPlaneTag, MAX_PLANES, false> m_PlaneTags;
	vec3 m_NearPlaneViewOrigin;
};
