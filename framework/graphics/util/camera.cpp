// ----------------------------------------------------------------
// File: camera.cpp
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#include <framework/base/libc.h>
#include <framework/base/math/math.h>
#include <framework/base/math/vectormath.h>
#include "camera.h"

// ----------------------------------------------------------------
// Function:	FCamera
// Description: N/A
// ----------------------------------------------------------------
FCamera::FCamera() : m_bViewMatDirty(true)
{
	SetUp(vec3(0, 1, 0));
	SetForward(vec3(0, 0, -1));
}

// ----------------------------------------------------------------
// Function:	~FCamera
// Description: N/A
// ----------------------------------------------------------------
FCamera::~FCamera()
{
}

// ----------------------------------------------------------------
// Function:	SetPosition
// Description: N/A
// ----------------------------------------------------------------
void FCamera::SetPosition(const vec3& Position)
{
	m_Position = Position;
	m_bViewMatDirty = true;
}

// ----------------------------------------------------------------
// Function:	SetUp
// Description: N/A
// ----------------------------------------------------------------
void FCamera::SetUp(const vec3& Up)
{
	m_Up = Up;
	m_Up.Normalize();
	m_bViewMatDirty = true;
}

// ----------------------------------------------------------------
// Function:	LookAt
// Description: N/A
// ----------------------------------------------------------------
void FCamera::LookAt(const vec3& Point)
{
	m_Forward = Point - m_Position;
	m_Forward.Normalize();
	m_bViewMatDirty = true;

	vec3 Vector = vec3(m_Forward.x, 0, m_Forward.z);

	// Horizontal angle
	if (Vector.z < 0)
		m_HAngle = -FVectorMath::GetAngle(Vector, vec3(1,0,0));
	else
		m_HAngle = FVectorMath::GetAngle(Vector, vec3(1,0,0));

	// Vertical angle
	if (m_Forward.y < 0)
		m_VAngle = -FVectorMath::GetAngle(Vector, m_Forward);
	else
		m_VAngle = FVectorMath::GetAngle(Vector, m_Forward);
}

// ----------------------------------------------------------------
// Function:	SetForward
// Description: N/A
// ----------------------------------------------------------------
void FCamera::SetForward(const vec3& View)
{
	m_Forward = View;
	m_Forward.Normalize();
	m_bViewMatDirty = true;

	vec3 Vector = vec3(m_Forward.x,0,m_Forward.z);

	// Horizontal angle
	if (Vector.z < 0)
		m_HAngle = -FVectorMath::GetAngle(Vector, vec3(1,0,0));
	else
		m_HAngle = FVectorMath::GetAngle(Vector, vec3(1,0,0));

	// Vertical angle
	if (m_Forward.y < 0)
		m_VAngle = -FVectorMath::GetAngle(Vector, m_Forward);
	else
		m_VAngle = FVectorMath::GetAngle(Vector, m_Forward);
}

// ----------------------------------------------------------------
// Function:	Move
// Description: N/A
// ----------------------------------------------------------------
void FCamera::Move(const vec3& Velocity)
{
	m_Position += Velocity;
	m_bViewMatDirty = true;
}

// ----------------------------------------------------------------
// Function:	Look
// Description: N/A
// ----------------------------------------------------------------
void FCamera::Look(const vec2& Delta)
{
	if (Delta.x == 0.0f && Delta.y == 0.0f)
		return;

	m_HAngle += Delta.x;
	m_VAngle -= Delta.y;
	m_VAngle = FClamp(m_VAngle, -FMath::PI_HALF + 0.01f, FMath::PI_HALF - 0.01f);

	if (m_HAngle > FMath::PI_TWO)
		m_HAngle -= FMath::PI_TWO;
	else if (m_VAngle < 0)
		m_HAngle += FMath::PI_TWO;

	fp32 CosYaw		= FMath::Cos(m_HAngle);
	fp32 SinYaw		= FMath::Sin(m_HAngle);
	fp32 SinPitch	= FMath::Sin(m_VAngle);
	fp32 CosPitch	= FMath::Cos(m_VAngle);

	m_Forward.x = CosYaw * CosPitch;
	m_Forward.y = SinPitch;
	m_Forward.z = SinYaw * CosPitch;
	m_bViewMatDirty = true;
}

// ----------------------------------------------------------------
// Function:	SetMatrix
// Description: N/A
// ----------------------------------------------------------------
void FCamera::SetMatrix(const FMatrix4& Mat)
{
	SetUp(Mat.GetYAxis());
	SetForward(Mat.GetZAxis());
	SetPosition(Mat.GetTranslation());
	UpdateMatrices();
}

// ----------------------------------------------------------------
// Function:	UpdateMatrices
// Description: N/A
// ----------------------------------------------------------------
void FCamera::UpdateMatrices()
{
	if (m_bViewMatDirty)
	{
		m_ViewMat = FVectorMath::ConstructLookAtMatrix(m_Position, m_Forward, m_Up);
		m_Mat = m_ViewMat.GetInverseOrthogonal();

		m_bViewMatDirty = false;
	}
}

// ----------------------------------------------------------------
// Function:	GetMatrix
// Description: N/A
// ----------------------------------------------------------------
const FMatrix4& FCamera::GetMatrix()
{
	UpdateMatrices();
	return m_Mat;
}

// ----------------------------------------------------------------
// Function:	GetViewMatrix
// Description: N/A
// ----------------------------------------------------------------
const FMatrix4& FCamera::GetViewMatrix()
{
	UpdateMatrices();
	return m_ViewMat;
}

// ----------------------------------------------------------------
// Function:	GetRight
// Description: N/A
// ----------------------------------------------------------------
vec3 FCamera::GetRight()
{
	return GetViewMatrix().GetRowV3(0);
}
