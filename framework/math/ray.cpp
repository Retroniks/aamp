// ----------------------------------------------------------------
// File: ray.cpp
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#include "ray.h"

using namespace NMath;

// ----------------------------------------------------------------
// Name:		None
// Description: None
// ----------------------------------------------------------------
CRay::CRay(const vec3 &_Start, const vec3 &_End) : m_Start(_Start), m_End(_End)
{
	m_Direction = (m_End - m_Start).Normalize();
}

// ----------------------------------------------------------------
// Name:		None
// Description: None
// ----------------------------------------------------------------
CRay::CRay(const vec3 &_Start, const vec3 &_End, const vec3 &_Dir) : m_Start(_Start), m_End(_End), m_Direction(_Dir)
{
}
