// ----------------------------------------------------------------
// File: sphere.h
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#ifndef _MATH_SPHERE_
#define _MATH_SPHERE_

#include <framework/func/vector.h>
#include "plane.h"

namespace NMath
{

	//
	// Sphere
	//
	//
	class CSphere
	{
	public:
		CSphere() { }
		CSphere(const vec3 &_Position, fp32 _Radius) : m_Position(_Position), m_Radius(_Radius) { }

		//
		void		SetPosition(const vec3 &_Position)			{ m_Position = _Position; }
		void		Displace(const vec3 &_Direction)			{ m_Position += _Direction; }

		const vec3&	Position()							const	{ return m_Position; }
		fp32		Radius()							const	{ return m_Radius; }

	private:
		vec3		m_Position;
		fp32		m_Radius;
	};

}

#endif
