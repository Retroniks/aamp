// ----------------------------------------------------------------
// File: ray.cpp
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#include "ray.h"

using namespace NFramework;

// ----------------------------------------------------------------
// Name:		None
// Description: None
// ----------------------------------------------------------------
CRay::CRay(const vec3 &Start, const vec3 &End) : m_Start(Start), m_End(End)
{
	m_Direction = (m_End - m_Start).Normalize();
}

// ----------------------------------------------------------------
// Name:		None
// Description: None
// ----------------------------------------------------------------
CRay::CRay(const vec3 &Start, const vec3 &End, const vec3 &Dir) : m_Start(Start), m_End(End), m_Direction(Dir)
{
}
