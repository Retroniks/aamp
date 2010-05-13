// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// File: clipvolume.h
//
// Copyright (C) Markus Buretorp
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

#ifndef FRAMEWORK_MATH_CLIPVOLUME
#define FRAMEWORK_MATH_CLIPVOLUME

#include <framework/math/vec3.h>
#include <framework/math/mat4.h>
#include <framework/math/plane.h>

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Class:		FClipVolume
// Description: View clip volume / frustum
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
class FClipVolume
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

	FClipVolume();
	~FClipVolume() {}

	void Extract(const mat4 &MVP, const vec3 &Origin = vec3(0, 0, 0), bool bNear = true, bool bFar = true);

	void SetViewPos(const vec3 &ViewPos) { m_ViewPos = ViewPos; }
	void AddPlane(const FPlane &Plane, LPlaneTag);
	void ClearPlanes();

	bool OverlapsPoint(const vec3 &Point) const;
	bool OverlapsPointCloud(const vec3 *pPoints, int nPoints) const;
	bool OverlapsSphere(const vec3 &Center, fp32 Radius) const;
	bool OverlapsBoundBox(const class FBoundBox &BoundBox) const;

	int GetNumPlanes()									const { return m_nPlanes; }
	const vec3& GetViewPos()							const { return m_ViewPos; }
	const FPlane& GetPlane(int i)						const { return m_Planes[i]; }
	const FPlane& GetPlane(int i, LPlaneTag &rType)		const { rType = m_PlaneTypes[i]; return m_Planes[i]; }
	const FPlane* GetFarPlane()							const;
	const FPlane* GetNearPlane()						const;

private:
	vec3 m_ViewPos;
	uint8 m_nPlanes;
	FPlane m_Planes[MAX_PLANES];
	LPlaneTag m_PlaneTypes[MAX_PLANES];
};

#endif
