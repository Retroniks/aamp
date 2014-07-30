// ----------------------------------------------------------------
// File: viewfrustum.h
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#pragma once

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

	FViewFrustum();
	~FViewFrustum() {}

	// Extract frustum from a view-projection matrix and a view origin
	void Extract(const mat4& VPMat, const vec3& ViewOrigin, bool bNear = true, bool bFar = true);

	// Set view origin
	void SetViewOrigin(const vec3& ViewOrigin) { m_ViewOrigin = ViewOrigin; }
	// Add a plane
	void AddPlane(const FPlane<fp32>& Plane, LPlaneTag);
	// Clear all planes
	void ClearPlanes();

	// Returns true if the specified point is inside the frustum
	bool OverlapsPoint(const vec3& Point) const;
	// Returns true if the specified point cloud is partly inside the frustum
	bool OverlapsPointCloud(const vec3* pPoints, int nPoints) const;
	// Returns true if the specified sphere is partly inside the frustum
	bool OverlapsSphere(const vec3& Center, fp32 Radius) const;
	// Returns true if the specified AABB is partly inside the frustum
	bool OverlapsBoundBox(const class FBoundBox& BoundBox) const;

	// Returns the number of planes
	int GetNumPlanes() const { return m_nPlanes; }
	// Returns the view origin
	const vec3& GetViewOrigin() const { return m_ViewOrigin; }
	// Returns the plane with the specified index
	const FPlane<fp32>& GetPlane(int i) const { return m_Planes[i]; }
	// Returns the plane and plane tag with the specified index
	const FPlane<fp32>& GetPlane(int i, LPlaneTag& rType) const { rType = m_PlaneTypes[i]; return m_Planes[i]; }
	// Returns the far plane or null if not found
	const FPlane<fp32>* GetFarPlane() const;
	// Returns the near plane or null if not found
	const FPlane<fp32>* GetNearPlane() const;

private:
	vec3 m_ViewOrigin;
	uint8 m_nPlanes;
	FPlane<fp32> m_Planes[MAX_PLANES];
	LPlaneTag m_PlaneTypes[MAX_PLANES];
};
