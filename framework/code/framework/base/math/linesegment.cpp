// ----------------------------------------------------------------
// File: linesegment.cpp
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#include <framework/base/math/mat4.h>
#include "linesegment.h"

// ----------------------------------------------------------------
// Function:	FLineSegment
// Description:	N/A
// ----------------------------------------------------------------
FLineSegment::FLineSegment(const vec3& Start, const vec3& End)
{
	m_End = End;
	m_Start = Start;
	m_Direction = End - Start;
	m_Length = vec3::Length(m_Direction);
	m_Direction /= m_Length;
}

// ----------------------------------------------------------------
// Function:	GetPointAt
// Description:	N/A
// ----------------------------------------------------------------
vec3 FLineSegment::GetPointAt(float32 t) const
{
	return m_Start + t * (m_End - m_Start);
}

// ----------------------------------------------------------------
// Function:	GetClosestApproach
// Description:	N/A
// ----------------------------------------------------------------
vec3 FLineSegment::GetClosestApproach(const vec3& Point) const
{
	const float32 t = vec3::Dot(m_Direction, Point - m_Start);

	if (t <= 0)
		return m_Start;
	if (t >= m_Length)
		return m_End;

	return m_Start + t * m_Direction;
}

// ----------------------------------------------------------------
// Function:	GetClosestApproach
// Description:	N/A
// ----------------------------------------------------------------
void FLineSegment::GetClosestApproach(const FLineSegment& Other, vec3& p0, vec3& p1) const
{
	const vec3 d0 = m_End - m_Start;
	const vec3 d1 = Other.m_End - Other.m_Start;

	const float32 a = vec3::Dot(d0, d0);
	const float32 b = vec3::Dot(d0, d1);
	const float32 c = vec3::Dot(d1, d1);

	const float32 Denomenator = a*c - b*b;

	if (FMath::Abs(Denomenator) > 1e-5f)
	{
		const float32 DenomenatorRcp = 1.0f / Denomenator;
		const float32 d = vec3::Dot(d0, m_Start - Other.m_Start);
		const float32 e = vec3::Dot(d1, m_Start - Other.m_Start);
		const float32 s = FClamp01((b*e - c*d) * DenomenatorRcp);
		const float32 t = FClamp01((a*e - b*d) * DenomenatorRcp);

		p0 = GetPointAt(s);
		p1 = Other.GetPointAt(t);
	}
	else
	{
		p0 = m_Start;
		p1 = Other.m_Start;
	}
}

// ----------------------------------------------------------------
// Function:	GetTransformed
// Description:	N/A
// ----------------------------------------------------------------
FLineSegment FLineSegment::GetTransformed(const FMatrix4x4<float32>& Transform) const
{
	return FLineSegment(Transform * m_Start, Transform * m_End);
}
