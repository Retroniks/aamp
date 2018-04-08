// ----------------------------------------------------------------
// File: serialize.h
//
// Copyright (C) Marcus Buretorp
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
FReader& operator >> (FReader& s, FVector2<T>& v)
{
	return s >> v.x >> v.y;
}

// ----------------------------------------------------------------
// Function:	operator <<
// Description: FVector2 serialization
// ----------------------------------------------------------------
template <typename T>
FWriter& operator << (FWriter& s, const FVector2<T>& v)
{
	return s << v.x << v.y;
}

// ----------------------------------------------------------------
// Function:	operator >>
// Description: FVector3 serialization
// ----------------------------------------------------------------
template <typename T>
FReader& operator >> (FReader& s, FVector3<T>& v)
{
	return s >> v.x >> v.y >> v.z;
}

// ----------------------------------------------------------------
// Function:	operator <<
// Description: FVector3 serialization
// ----------------------------------------------------------------
template <typename T>
FWriter& operator << (FWriter& s, const FVector3<T>& v)
{
	return s << v.x << v.y << v.z;
}

// ----------------------------------------------------------------
// Function:	operator >>
// Description: FVector4 serialization
// ----------------------------------------------------------------
template <typename T>
FReader& operator >> (FReader& s, FVector4<T>& v)
{
	return s >> v.x >> v.y >> v.z >> v.w;
}

// ----------------------------------------------------------------
// Function:	operator <<
// Description: FVector4 serialization
// ----------------------------------------------------------------
template <typename T>
FWriter& operator << (FWriter& s, const FVector4<T>& v)
{
	return s << v.x << v.y << v.z << v.w;
}

// ----------------------------------------------------------------
// Function:	operator >>
// Description: Plane serialization
// ----------------------------------------------------------------
template <typename T>
FReader& operator >> (FReader& s, FPlane<T>& p)
{
	return s >> p.m_Coefficients;
}

// ----------------------------------------------------------------
// Function:	operator <<
// Description: Plane serialization
// ----------------------------------------------------------------
template <typename T>
FWriter& operator << (FWriter& s, const FPlane<T>& p)
{
	return s << p.m_Coefficients;
}

// ----------------------------------------------------------------
// Function:	operator >>
// Description: Winding serialization
// ----------------------------------------------------------------
template <typename T>
FReader& operator >> (FReader& s, FWinding<T>& w)
{
	return s >> w.m_Vertices;
}

// ----------------------------------------------------------------
// Function:	operator <<
// Description: Winding serialization
// ----------------------------------------------------------------
template <typename T>
FWriter& operator << (FWriter& s, const FWinding<T>& w)
{
	return s << w.m_Vertices;
}
