// ----------------------------------------------------------------
// File: spline.h
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#pragma once

#include <framework/base/container/array.h>
#include <framework/base/math/vec3.h>

// ----------------------------------------------------------------
// Class:		FSplineRN
// Description: Rounded Non-Uniform Spline (Game Programming Gems 4)
// ----------------------------------------------------------------
class FSplineRN
{
	struct LNode
	{
		vec3 m_Position;
		vec3 m_Velocity;
		fp32 m_DistanceToNext;
	};

public:
	FSplineRN() : m_MaxDistance(0.0f) { }
	~FSplineRN() { }

	// Begin spline construction. Will clear the current spline
	void AddBegin();
	// Adds a node. Must be called after AddBegin and before AddEnd
	void AddNode(const vec3& Position);
	// End spline construction
	void AddEnd();

	// Evaluate spline at the specified time t [0,1]
	vec3 Evaluate(fp32 Time);
	// Evaluate spline at the specified time t [0,1] with tangent vector
	void Evaluate(fp32 Time, vec3* pPosition, vec3* pTangent);

	// Returns the number of nodes
	int GetNumNodes() const { return m_Nodes.GetLength(); }
	// Returns an approximation of the spline length
	fp32 GetApproxLength() const { return m_MaxDistance; }

private:
	vec3 GetStartVelocity(int iNode);
	vec3 GetEndVelocity(int iNode);

	FArrayPOD<LNode> m_Nodes;
	fp32 m_MaxDistance;
};
