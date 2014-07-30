// ----------------------------------------------------------------
// File: spline.cpp
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#include <framework/base/math/mat4.h>
#include "spline.h"

// cubic curve defined by 2 positions and 2 velocities
vec3 GetPositionOnCubic(const vec3& StartPos, const vec3& StartVel, const vec3& EndPos, const vec3& EndVel, fp32 Time)
{
	// FIXME: SIMD optimize
	static mat4 Hermite(
		vec4( 2,-3, 0, 1),
		vec4(-2, 3, 0, 0),
		vec4( 1,-2, 1, 0),
		vec4( 1,-1, 0, 0)
	);

	mat4 M;
	M.ConstructIdentity();
	M.SetRowV3(0, StartPos);
	M.SetRowV3(1, EndPos);
	M.SetRowV3(2, StartVel);
	M.SetRowV3(3, EndVel);
	M = Hermite * M;

	vec3 TimeVector(Time*Time*Time, Time*Time, Time);
	return TimeVector * M;
}

// ----------------------------------------------------------------
// Function:	AddBegin
// Description: N/A
// ----------------------------------------------------------------
void FSplineRN::AddBegin()
{
	m_MaxDistance = 0.0f;
	m_Nodes.Clear();
}

// ----------------------------------------------------------------
// Function:	AddNode
// Description: N/A
// ----------------------------------------------------------------
void FSplineRN::AddNode(const vec3& Position)
{
	if (m_Nodes.IsNonEmpty())
	{
		LNode& rLast = m_Nodes.GetLast();
		rLast.m_Distance = rLast.m_Position.GetDistanceTo(Position);
		m_MaxDistance += rLast.m_Distance;
	}

	LNode Node;
	Node.m_Position = Position;
	m_Nodes.PushBack(Node);
}

// ----------------------------------------------------------------
// Function:	AddEnd
// Description: N/A
// ----------------------------------------------------------------
void FSplineRN::AddEnd()
{
	int nNodes = m_Nodes.GetLength();
	if (nNodes >= 2)
	{
		for (int i = 1; i< nNodes - 1; i++)
		{
			m_Nodes[i].m_Velocity = vec3::NormalizeSafe(m_Nodes[i+1].m_Position - m_Nodes[i].m_Position) - vec3::NormalizeSafe(m_Nodes[i-1].m_Position - m_Nodes[i].m_Position);
			m_Nodes[i].m_Velocity.NormalizeSafe();
		}

		// Calculate start and end velocities
		m_Nodes[0].m_Velocity = GetStartVelocity(0);
		m_Nodes[nNodes-1].m_Velocity = GetEndVelocity(nNodes-1);
	}
}

// ----------------------------------------------------------------
// Function:	Evaluate
// Description: N/A
// ----------------------------------------------------------------
vec3 FSplineRN::Evaluate(fp32 Time)
{
	vec3 Position;
	Evaluate(Time, &Position, nullptr);
	return Position;
}

// ----------------------------------------------------------------
// Function:	Evaluate
// Description: N/A
// ----------------------------------------------------------------
void FSplineRN::Evaluate(fp32 Time, vec3* pPosition, vec3* pTangent)
{
	F_ASSERT(m_Nodes.GetLength() >= 2);

	fp32 Distance = Time * m_MaxDistance;
	fp32 CurrentDistance = 0.f;

	int iNode = 0;
	int nNodes = m_Nodes.GetLength();

	// FIXME: Binary search
	while (CurrentDistance + m_Nodes[iNode].m_Distance < Distance && iNode < nNodes)
	{
		CurrentDistance += m_Nodes[iNode].m_Distance;
		iNode++;
	}

	fp32 t = (Distance - CurrentDistance) / m_Nodes[iNode].m_Distance; // t in range 0 - 1
	vec3 StartVel = m_Nodes[iNode].m_Velocity * m_Nodes[iNode].m_Distance;
	vec3 EndVel = m_Nodes[iNode+1].m_Velocity * m_Nodes[iNode].m_Distance;
	
	*pPosition = GetPositionOnCubic(m_Nodes[iNode].m_Position, StartVel, m_Nodes[iNode+1].m_Position, EndVel, t);
	
	if (pTangent)
	{
		const fp32 Epsilon = 1e-4f;
		vec3 Position2 = GetPositionOnCubic(m_Nodes[iNode].m_Position, StartVel, m_Nodes[iNode+1].m_Position, EndVel, t+Epsilon);
		*pTangent = vec3::Normalize(*pPosition - Position2);
	}
}

// ----------------------------------------------------------------
// Function:	GetStartVelocity
// Description: N/A
// ----------------------------------------------------------------
vec3 FSplineRN::GetStartVelocity(int iNode)
{
	vec3 Temp = 3.0f * (m_Nodes[iNode+1].m_Position - m_Nodes[iNode].m_Position)/m_Nodes[iNode].m_Distance;
	return (Temp - m_Nodes[iNode+1].m_Velocity)*0.5f;
}

// ----------------------------------------------------------------
// Function:	GetEndVelocity
// Description: N/A
// ----------------------------------------------------------------
vec3 FSplineRN::GetEndVelocity(int iNode)
{
	vec3 temp = 3.f*(m_Nodes[iNode].m_Position - m_Nodes[iNode-1].m_Position)/m_Nodes[iNode-1].m_Distance;
	return (temp - m_Nodes[iNode-1].m_Velocity)*0.5f;
}
