// ----------------------------------------------------------------
// File: camera.cpp
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#include <framework/base/math/math.h>
#include <framework/base/math/vectormath.h>
#include "camera.h"

// ----------------------------------------------------------------
// Function:	FCamera
// Description:	N/A
// ----------------------------------------------------------------
FCamera::FCamera() : m_bViewTransformDirty(true)
{
	SetUp(vec3(0, 1, 0));
	SetForward(vec3(0, 0, -1));
}

// ----------------------------------------------------------------
// Function:	~FCamera
// Description:	N/A
// ----------------------------------------------------------------
FCamera::~FCamera()
{
}

// ----------------------------------------------------------------
// Function:	SetPosition
// Description:	N/A
// ----------------------------------------------------------------
void FCamera::SetPosition(const vec3& Position)
{
	m_Position = Position;
	m_bViewTransformDirty = true;
}

// ----------------------------------------------------------------
// Function:	SetUp
// Description:	N/A
// ----------------------------------------------------------------
void FCamera::SetUp(const vec3& Up)
{
	m_Up = vec3::Normalize(Up);
	m_bViewTransformDirty = true;
}

// ----------------------------------------------------------------
// Function:	LookAt
// Description:	N/A
// ----------------------------------------------------------------
void FCamera::LookAt(const vec3& Point)
{
	m_Forward = vec3::Normalize(Point - m_Position);
	m_bViewTransformDirty = true;

	const vec3 Vector = vec3(m_Forward.x, 0.0f, m_Forward.z);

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
// Description:	N/A
// ----------------------------------------------------------------
void FCamera::SetForward(const vec3& View)
{
	m_Forward = vec3::Normalize(View);
	m_bViewTransformDirty = true;

	const vec3 Vector = vec3(m_Forward.x, 0.0f, m_Forward.z);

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
// Description:	N/A
// ----------------------------------------------------------------
void FCamera::Move(const vec3& Velocity)
{
	m_Position += Velocity;
	m_bViewTransformDirty = true;
}

// ----------------------------------------------------------------
// Function:	Look
// Description:	N/A
// ----------------------------------------------------------------
void FCamera::Look(const vec2& Delta)
{
	if (Delta.x == 0.0f && Delta.y == 0.0f)
		return;

	m_HAngle += Delta.x;
	m_VAngle -= Delta.y;
	m_VAngle = FClamp(m_VAngle, -FMath::Numbers<float32>::PI_HALF + 0.01f, FMath::Numbers<float32>::PI_HALF - 0.01f);

	if (m_HAngle > FMath::Numbers<float32>::PI_TWO)
		m_HAngle -= FMath::Numbers<float32>::PI_TWO;
	else if (m_VAngle < 0)
		m_HAngle += FMath::Numbers<float32>::PI_TWO;

	const float32 CosYaw = FMath::Cos(m_HAngle);
	const float32 SinYaw = FMath::Sin(m_HAngle);
	const float32 SinPitch = FMath::Sin(m_VAngle);
	const float32 CosPitch = FMath::Cos(m_VAngle);

	m_Forward.x = CosYaw * CosPitch;
	m_Forward.y = SinPitch;
	m_Forward.z = SinYaw * CosPitch;
	m_bViewTransformDirty = true;
}

// ----------------------------------------------------------------
// Function:	UpdateMatrices
// Description:	N/A
// ----------------------------------------------------------------
void FCamera::UpdateMatrices()
{
	if (m_bViewTransformDirty)
	{
		m_ViewTransform = FVectorMath::ConstructLookAtMatrix(m_Position, m_Forward, m_Up);
		m_InverseViewTransform = mat4::InverseOrthogonal(m_ViewTransform);
		m_bViewTransformDirty = false;
	}
}

// ----------------------------------------------------------------
// Function:	GetInverseViewTransform
// Description:	N/A
// ----------------------------------------------------------------
const mat4& FCamera::GetInverseViewTransform()
{
	UpdateMatrices();
	return m_InverseViewTransform;
}

// ----------------------------------------------------------------
// Function:	GetViewTransform
// Description:	N/A
// ----------------------------------------------------------------
const mat4& FCamera::GetViewTransform()
{
	UpdateMatrices();
	return m_ViewTransform;
}

// ----------------------------------------------------------------
// Function:	GetRight
// Description:	N/A
// ----------------------------------------------------------------
vec3 FCamera::GetRight()
{
	return GetViewTransform().GetRow3(0);
}
