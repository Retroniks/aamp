// ----------------------------------------------------------------
// File: ray.h
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#ifndef FRAMEWORK_MATH_RAY
#define FRAMEWORK_MATH_RAY

#include "vector3.h"

namespace NFramework
{

	//
	// Ray
	//
	class CRay
	{
	public:
		CRay() { }
		CRay(const vec3 &Start, const vec3 &End);
		CRay(const vec3 &Start, const vec3 &End, const vec3 &Dir); // Optimization hack! Only if dir is computed

		bool	TouchesPoint(const vec3 &Point);
		vec3	ClosestPoint(const vec3 &Point);

		//
		vec3	m_Start;
		vec3	m_End;
		vec3	m_Direction;
	};

}

#endif
