// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// File: intersect.h
//
// Copyright (C) Markus Buretorp
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

#pragma once

#include <framework/base/base.h>
#include <framework/base/math/vec3.h>

// Forward declarations
class FBoundBox;
class FPlane;
class FSphere;
class FTriangle;
class FLineSegment;

// Structures
struct FRayIntersection
{
	vec3 m_Position;
	vec3 m_Normal;
	fp32 m_Distance;
};

// Intersection functions
bool QueryIntersection(const FLineSegment&, const FPlane&, FRayIntersection&);
bool QueryIntersection(const FLineSegment&, const FSphere&, FRayIntersection&);
bool QueryIntersection(const FLineSegment&, const FTriangle&, FRayIntersection&);
