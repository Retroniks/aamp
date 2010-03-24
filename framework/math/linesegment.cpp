// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// File: linesegment.cpp
//
// Copyright (C) Markus Buretorp
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

#include "linesegment.h"

using namespace NFramework;

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	CLineSegment
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
CLineSegment::CLineSegment(const vec3 &Start, const vec3 &End)
{
	m_End = End;
	m_Start = Start;
	m_Direction = (End - Start);
	m_Direction.Normalize();
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	GetPointAt
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
vec3 NFramework::CLineSegment::GetPointAt(fp32 t) const
{
	return m_Start + t * (m_End - m_Start);
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	GetClosestApproach
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void NFramework::CLineSegment::GetClosestApproach(const CLineSegment &Other, vec3 &p0, vec3 &p1) const
{
	vec3 d0 = m_End - m_Start;
	vec3 d1 = Other.m_End - Other.m_Start;

	fp32 a = Dot(d0, d0);
	fp32 b = Dot(d0, d1);
	fp32 c = Dot(d1, d1);
	fp32 d = Dot(d0, m_Start - Other.m_Start);
	fp32 e = Dot(d1, m_Start - Other.m_Start);

	fp32 Denomenator = a*c - b*b;

	if (FAbs(Denomenator) > 1e-5f)
	{
		fp32 s = Saturate((b*e - c*d) / Denomenator);
		fp32 t = Saturate((a*e - b*d) / Denomenator);

		p0 = GetPointAt(s);
		p1 = Other.GetPointAt(t);
	}
	else
	{
		p0 = m_Start;
		p1 = Other.m_Start;
	}
}
