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

		bool    	PointInside(const vec3 &_Point) const;
		bool    	SphereInside(const vec3 &_SphereCenter, fp32 _Radius) const;
		bool    	CubeInside(const vec3 &_CubeCenter, fp32 _Size) const;
		bool		BoxInside(const vec3 &_BoxCenter, const vec3 &_BoxSize) const;
//		bool    	RectInFrustum(const vec3 &,const vec3 &,const vec3 &,const vec3 &)	const;

	private:
		fp32	   	m_Frustum[6][4];
	};

}

#endif
