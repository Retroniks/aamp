// ----------------------------------------------------------------
// File: serialize.h
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#pragma once

#include <framework/base/container/serialize.h>
#include "winding.h"
#include "plane.h"
#include "vec4.h"
#include "vec3.h"
#include "vec2.h"

// ----------------------------------------------------------------
// Function:	operator >>
// Description: FVector2 serialization
// ----------------------------------------------------------------
template <typename T>
FInputStream& operator >> (FInputStream& s, FVector2<T>& v)
{
	return s >> v.x >> v.y;
}

// ----------------------------------------------------------------
// Function:	operator <<
// Description: FVector2 serialization
// ----------------------------------------------------------------
template <typename T>
FOutputStream& operator << (FOutputStream& s, const FVector2<T>& v)
{
	return s << v.x << v.y;
}

// ----------------------------------------------------------------
// Function:	operator >>
// Description: FVector3 serialization
// ----------------------------------------------------------------
template <typename T>
FInputStream& operator >> (FInputStream& s, FVector3<T>& v)
{
	return s >> v.x >> v.y >> v.z;
}

// ----------------------------------------------------------------
// Function:	operator <<
// Description: FVector3 serialization
// ----------------------------------------------------------------
template <typename T>
FOutputStream& operator << (FOutputStream& s, const FVector3<T>& v)
{
	return s << v.x << v.y << v.z;
}

// ----------------------------------------------------------------
// Function:	operator >>
// Description: FVector4 serialization
// ----------------------------------------------------------------
template <typename T>
FInputStream& operator >> (FInputStream& s, FVector4<T>& v)
{
	return s >> v.x >> v.y >> v.z >> v.w;
}

// ----------------------------------------------------------------
// Function:	operator <<
// Description: FVector4 serialization
// ----------------------------------------------------------------
template <typename T>
FOutputStream& operator << (FOutputStream& s, const FVector4<T>& v)
{
	return s << v.x << v.y << v.z << v.w;
}

// ----------------------------------------------------------------
// Function:	operator >>
// Description: Plane serialization
// ----------------------------------------------------------------
template <typename T>
FInputStream& operator >> (FInputStream& s, FPlane<T>& p)
{
	return s >> p.m_Coefficients;
}

// ----------------------------------------------------------------
// Function:	operator <<
// Description: Plane serialization
// ----------------------------------------------------------------
template <typename T>
FOutputStream& operator << (FOutputStream& s, const FPlane<T>& p)
{
	return s << p.m_Coefficients;
}

// ----------------------------------------------------------------
// Function:	operator >>
// Description: Winding serialization
// ----------------------------------------------------------------
template <typename T>
FInputStream& operator >> (FInputStream& s, FWinding<T>& w)
{
	return s >> w.m_Vertices;
}

// ----------------------------------------------------------------
// Function:	operator <<
// Description: Winding serialization
// ----------------------------------------------------------------
template <typename T>
FOutputStream& operator << (FOutputStream& s, const FWinding<T>& w)
{
	return s << w.m_Vertices;
}
