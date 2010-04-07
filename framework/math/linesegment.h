// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// File: linesegment.h
//
// Copyright (C) Markus Buretorp
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

#ifndef FRAMEWORK_MATH_LINESEGMENT
#define FRAMEWORK_MATH_LINESEGMENT

#include "vec3.h"

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Class:		CLineSegment
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
class CLineSegment
{
public:
	CLineSegment() { }
	CLineSegment(const vec3 &Start, const vec3 &End);

	vec3 GetPointAt(fp32 t) const; // t = [0, 1]
	void GetClosestApproach(const CLineSegment &Other, vec3 &p0, vec3 &p1) const;

	fp32 GetLength()				const	{ return m_Start.GetDistanceTo(m_End); }
	const vec3& GetDirection()		const	{ return m_Direction; }
	const vec3& GetStartPoint()		const	{ return m_Start; }
	const vec3& GetEndPoint()		const	{ return m_End; }

private:
	vec3	m_Direction;
	vec3	m_Start;
	vec3	m_End;
};

#endif
