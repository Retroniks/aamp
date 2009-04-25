// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// File: frustum.h
//
// Copyright (C) Markus Buretorp
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

#ifndef FRAMEWORK_MATH_FRUSTUM
#define FRAMEWORK_MATH_FRUSTUM

#include <framework/math/vec3.h>
#include <framework/math/mat4.h>
#include <framework/math/plane.h>

namespace NFramework
{
	// View frustum
	class CFrustum
	{
		enum
		{
			MAX_PLANES = 10
		};

	public:
		CFrustum();
		~CFrustum() {}

		void Extract(const mat4 &MVP, bool bFar = true, bool bNear = true);
		void AddPlane(const CPlane &Plane);
		void ClearPlanes();

		bool OverlapsPoint(const vec3 &Point) const;
		bool OverlapsPointSet(const vec3 *pPoints, int NumPoints) const;
		bool OverlapsSphere(const vec3 &Center, fp32 Radius) const;
		bool OverlapsAABB(const class CAABB &AABB) const;

		int GetNumPlanes()				const { return m_NumPlanes; }
		const CPlane& GetPlane(int i)	const { return m_Planes[i]; }

	private:
		uint8 m_NumPlanes;
		CPlane m_Planes[MAX_PLANES];
	};
}

#endif
