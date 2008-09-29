// ----------------------------------------------------------------
// File: linesegment.cpp
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#include "linesegment.h"

using namespace NFramework;

// ----------------------------------------------------------------
// Name:		None
// Description: None
// ----------------------------------------------------------------
CLineSegment::CLineSegment(const vec3 &Start, const vec3 &End)
{
	m_End = End;
	m_Start = Start;
	m_Direction = (End - Start).Normalize();
}
