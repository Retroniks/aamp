// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// File: viewclip.h
//
// Copyright (C) Markus Buretorp
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

#ifndef FRAMEWORK_MATH_VIEWCLIP
#define FRAMEWORK_MATH_VIEWCLIP

#include <framework/math/vec3.h>
#include <framework/math/mat4.h>
#include <framework/math/plane.h>

namespace NFramework
{
	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	// Class:		CViewClip
	// Description: View clip volume / Frustum
	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	class CViewClip
	{
		enum
		{
			MAX_PLANES = 10
		};

	public:
		enum EPlaneTag
		{
			PLANETAG_FAR,
			PLANETAG_NEAR,
			PLANETAG_SIDE
		};

		CViewClip();
		~CViewClip() {}

		void Extract(const mat4 &MVP, const vec3 &Origin = vec3(0, 0, 0), bool bNear = true, bool bFar = true);

		void SetOrigin(const vec3 &Origin) { m_Origin = Origin; }
		void AddPlane(const CPlane &Plane, EPlaneTag);
		void ClearPlanes();

		bool OverlapsPoint(const vec3 &Point) const;
		bool OverlapsPointCloud(const vec3 *pPoints, int nPoints) const;
		bool OverlapsSphere(const vec3 &Center, fp32 Radius) const;
		bool OverlapsAABB(const class CAABB &AABB) const;

		int GetNumPlanes()									const { return m_nPlanes; }
		const vec3& GetOrigin()								const { return m_Origin; }
		const CPlane& GetPlane(int i)						const { return m_Planes[i]; }
		const CPlane& GetPlane(int i, EPlaneTag &rType)		const { rType = m_PlaneTypes[i]; return m_Planes[i]; }
		const CPlane* GetFarPlane()							const;
		const CPlane* GetNearPlane()						const;

	private:
		vec3 m_Origin;
		uint8 m_nPlanes;
		CPlane m_Planes[MAX_PLANES];
		EPlaneTag m_PlaneTypes[MAX_PLANES];
	};
}

#endif
