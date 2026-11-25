// ----------------------------------------------------------------
// File: spline.cpp
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#include <framework/base/math/mat4.h>
#include "spline.h"

// ----------------------------------------------------------------
// Function:	GetPositionOnCubic
// Description:	Cubic curve defined by 2 positions and 2 velocities
// ----------------------------------------------------------------
vec3 GetPositionOnCubic(const vec3& StartPos, const vec3& StartVel, const vec3& EndPos, const vec3& EndVel, float32 Time)
{
	// FIXME: SIMD optimize
	static mat4 Hermite(
		vec4( 2,-3, 0, 1),
		vec4(-2, 3, 0, 0),
		vec4( 1,-2, 1, 0),
		vec4( 1,-1, 0, 0)
	);

	mat4 M = mat4::ConstructIdentity();
	M.SetRow3(0, StartPos);
	M.SetRow3(1, EndPos);
	M.SetRow3(2, StartVel);
	M.SetRow3(3, EndVel);
	M = Hermite * M;

	vec3 TimeVector(Time*Time*Time, Time*Time, Time);
	return TimeVector * M;
}

// ----------------------------------------------------------------
// Function:	AddBegin
// Description:	N/A
// ----------------------------------------------------------------
void FSplineRN::AddBegin()
{
	m_MaxDistance = 0.0f;
	m_Nodes.Clear();
}

// ----------------------------------------------------------------
// Function:	AddNode
// Description:	N/A
// ----------------------------------------------------------------
void FSplineRN::AddNode(const vec3& Position)
{
	if (m_Nodes.IsNonEmpty())
	{
		LNode& rLast = m_Nodes.GetLast();
		rLast.m_DistanceToNext = vec3::Distance(rLast.m_Position, Position);
		m_MaxDistance += rLast.m_DistanceToNext;
	}

	LNode Node;
	Node.m_Position = Position;
	Node.m_DistanceToNext = 0.0f;
	m_Nodes.PushBack(Node);
}

// ----------------------------------------------------------------
// Function:	AddEnd
// Description:	N/A
// ----------------------------------------------------------------
void FSplineRN::AddEnd()
{
	int nNodes = m_Nodes.GetNum();
	if (nNodes >= 2)
	{
		for (int i = 1; i< nNodes - 1; i++)
		{
			m_Nodes[i].m_Velocity = vec3::NormalizeSafe(m_Nodes[i+1].m_Position - m_Nodes[i].m_Position) - vec3::NormalizeSafe(m_Nodes[i-1].m_Position - m_Nodes[i].m_Position);
			m_Nodes[i].m_Velocity = vec3::NormalizeSafe(m_Nodes[i].m_Velocity);
		}

		// Calculate start and end velocities
		m_Nodes[0].m_Velocity = GetStartVelocity(0);
		m_Nodes[nNodes-1].m_Velocity = GetEndVelocity(nNodes-1);
	}
}

// ----------------------------------------------------------------
// Function:	Evaluate
// Description:	N/A
// ----------------------------------------------------------------
vec3 FSplineRN::Evaluate(float32 Time)
{
	vec3 Position;
	Evaluate(Time, &Position, nullptr);
	return Position;
}

// ----------------------------------------------------------------
// Function:	Evaluate
// Description:	N/A
// ----------------------------------------------------------------
void FSplineRN::Evaluate(float32 Time, vec3* pPosition, vec3* pTangent)
{
	F_ASSERT(Time >= 0.0f && Time <= 1.0f);
	F_ASSERT(m_Nodes.GetNum() >= 2);

	const float32 Distance = Time * m_MaxDistance;
	float32 CurrentDistance = 0.0f;

	const int nNodes = m_Nodes.GetNum();
	int iNode = 0;

	// FIXME: Binary search
	// FIXME: Will iNode always be in range?
	while (CurrentDistance + m_Nodes[iNode].m_DistanceToNext < Distance && iNode < nNodes)
	{
		CurrentDistance += m_Nodes[iNode].m_DistanceToNext;
		iNode++;
	}

	const float32 t = (Distance - CurrentDistance) / m_Nodes[iNode].m_DistanceToNext; // t in range 0 - 1
	const vec3 StartVel = m_Nodes[iNode].m_Velocity * m_Nodes[iNode].m_DistanceToNext;
	const vec3 EndVel = m_Nodes[iNode + 1].m_Velocity * m_Nodes[iNode].m_DistanceToNext;

	*pPosition = GetPositionOnCubic(m_Nodes[iNode].m_Position, StartVel, m_Nodes[iNode+1].m_Position, EndVel, t);

	if (pTangent)
	{
		const float32 Epsilon = 1e-4f;
		const vec3 Position2 = GetPositionOnCubic(m_Nodes[iNode].m_Position, StartVel, m_Nodes[iNode+1].m_Position, EndVel, t+Epsilon);
		*pTangent = vec3::Normalize(*pPosition - Position2);
	}
}

// ----------------------------------------------------------------
// Function:	GetStartVelocity
// Description:	N/A
// ----------------------------------------------------------------
vec3 FSplineRN::GetStartVelocity(int iNode)
{
	const vec3 Temp = 3.0f * (m_Nodes[iNode + 1].m_Position - m_Nodes[iNode].m_Position) / m_Nodes[iNode].m_DistanceToNext;
	return (Temp - m_Nodes[iNode+1].m_Velocity) * 0.5f;
}

// ----------------------------------------------------------------
// Function:	GetEndVelocity
// Description:	N/A
// ----------------------------------------------------------------
vec3 FSplineRN::GetEndVelocity(int iNode)
{
	const vec3 Temp = 3.0f * (m_Nodes[iNode].m_Position - m_Nodes[iNode - 1].m_Position) / m_Nodes[iNode - 1].m_DistanceToNext;
	return (Temp - m_Nodes[iNode-1].m_Velocity) * 0.5f;
}
