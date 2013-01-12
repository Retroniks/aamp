// ----------------------------------------------------------------
// File: intersect.h
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#pragma once

#include <framework/base/base.h>
#include <framework/base/math/vec3.h>

// Forward declarations
class FPlane;
class FSphere;
class FTriangle;
class FBoundBox;
class FLineSegment;

// Structures
struct FRayIntersection
{
	vec3 m_Position;
	vec3 m_Normal;
	fp32 m_Distance;
};

// Intersection functions
bool FQueryIntersection(const FLineSegment&, const FPlane&, FRayIntersection&);
bool FQueryIntersection(const FLineSegment&, const FSphere&, FRayIntersection&);
bool FQueryIntersection(const FLineSegment&, const FTriangle&, FRayIntersection&);
