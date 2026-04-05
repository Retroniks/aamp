// ----------------------------------------------------------------
// File: sphere.h
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#pragma once

#include "vec3.h"

// ----------------------------------------------------------------
// Class:		FSphere
// Description:	N/A
// ----------------------------------------------------------------
class FSphere
{
public:
	// Constructs a infinite small sphere
	FSphere() : m_Radius(0.0) { }
	// Constructs a sphere with a given position and size
	FSphere(const vec3& Position, fp32 Radius) : m_Position(Position), m_Radius(Radius) { }

	// Returns the position of the sphere
	const vec3&	GetPosition() const { return m_Position; }
	// Returns the radius of the sphere
	fp32 GetRadius() const { return m_Radius; }

private:
	vec3 m_Position;
	fp32 m_Radius;
};
