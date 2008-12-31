// ----------------------------------------------------------------
// File: frustum.h
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#ifndef FRAMEWORK_MATH_FRUSTUM
#define FRAMEWORK_MATH_FRUSTUM

#include <framework/math/vec3.h>
#include <framework/math/plane.h>

class mat4;

namespace NFramework
{
	// View frustum
	class CFrustum
	{
	public:
		enum
		{
			PLANE_RIGHT,
			PLANE_LEFT,
			PLANE_BOTTOM,
			PLANE_TOP,
			PLANE_FAR,
			PLANE_NEAR,

			IGNORE_NEAR_PLANE	= 1,
			IGNORE_FAR_PLANE	= 2
		};

		CFrustum();

		void Extract(const mat4 &MVP);
		void ExtractFromOpenGL();

		void SetIgnoreFlags(int Flags)						{ m_IgnoreFlags = Flags; }
		void SetPlane(int iPlane, const CPlane &Plane)		{ m_Planes[iPlane] = Plane; }

		bool OverlapsPoint(const vec3 &Point) const;
		bool OverlapsSphere(const vec3 &Center, fp32 Radius) const;
		bool OverlapsAABB(const class CAABB &AABB) const;

	private:
		bool IgnorePlane(int i) const;

		uint8 m_IgnoreFlags;
		CPlane m_Planes[6];
	};
}

#endif
