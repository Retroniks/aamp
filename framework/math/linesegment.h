// ----------------------------------------------------------------
// File: linesegment.h
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#ifndef FRAMEWORK_MATH_LINESEGMENT
#define FRAMEWORK_MATH_LINESEGMENT

#include "vec3.h"

namespace NFramework
{
	//
	// Line Segment
	//
	class CLineSegment
	{
	public:
		CLineSegment() { }
		CLineSegment(const vec3 &Start, const vec3 &End);

		const vec3& GetDirection()		const { return m_Direction; }
		const vec3& GetStartPoint()		const { return m_Start; }
		const vec3& GetEndPoint()		const { return m_End; }

	private:
		vec3	m_Direction;
		vec3	m_Start;
		vec3	m_End;
	};
}

#endif
