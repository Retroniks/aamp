// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// File: sphere.h
//
// Copyright (C) Markus Buretorp
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

#ifndef FRAMEWORK_MATH_SPHERE
#define FRAMEWORK_MATH_SPHERE

#include "plane.h"

namespace NFramework
{
	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	// Class:		CSphere
	// Description: N/A
	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	class CSphere
	{
	public:
		CSphere() { }
		CSphere(const vec3 &Position, fp32 Radius) : m_Position(Position), m_Radius(Radius) { }

		void		SetPosition(const vec3 &Position)			{ m_Position = Position; }
		void		Displace(const vec3 &Direction)				{ m_Position += Direction; }

		const vec3&	GetPosition()						const	{ return m_Position; }
		fp32		GetRadius()							const	{ return m_Radius; }

	private:
		vec3		m_Position;
		fp32		m_Radius;
	};
}

#endif
																					