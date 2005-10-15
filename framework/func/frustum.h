// ----------------------------------------------------------------
// File: frustum.h
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#ifndef _FRAMEWORK_FRUSTUM_
#define _FRAMEWORK_FRUSTUM_

#include <framework/math/vector3.h>

namespace NFramework
{

	//
	// Frustum
	//
	class CFrustum
	{
	public:
		void    	Extract();

		bool    	OverlapsPoint(const vec3 &Point) const;
		bool    	OverlapsSphere(const vec3 &Center, fp32 Radius) const;
		bool    	OverlapsCube(const vec3 &Center, fp32 Extent) const;
		bool		OverlapsAABB(const vec3 &Center, const vec3 &Extent) const;
//		bool    	RectInFrustum(const vec3 &,const vec3 &,const vec3 &,const vec3 &)	const;

	private:
		fp32	   	m_Frustum[6][4];
	};

}

#endif
