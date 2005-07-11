// ----------------------------------------------------------------
// File: ray.h
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#ifndef _MATH_RAY_
#define _MATH_RAY_

#include "vector3.h"

namespace NMath
{

	//
	// Ray
	//
	class CRay
	{
	public:
		CRay() { }
		CRay(const vec3 &_Start, const vec3 &_End);
		CRay(const vec3 &_Start, const vec3 &_End, const vec3 &_Dir);

		bool	PointTouches(const vec3 &_Point);
		vec3	ClosestPoint(const vec3 &_Point);

		//
		vec3	m_Start;
		vec3	m_End;
		vec3	m_Direction;
	};

}

#endif
