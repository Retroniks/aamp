// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// File: camera.cpp
//
// Copyright (C) Markus Buretorp
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

#include <framework/base/libc.h>
#include <framework/math/math.h>
#include "camera.h"

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	CCamera
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
CCamera::CCamera() : m_bViewMatrixDirty(true)
{
	SetUp(vec3(0, 1, 0));
	SetForward(vec3(0, 0, -1));
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	~CCamera
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
CCamera::~CCamera()
{
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	SetPosition
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void CCamera::SetPosition(const vec3 &Position)
{
	m_Position = Position;
	m_bViewMatrixDirty = true;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	SetUp
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void CCamera::SetUp(const vec3 &v)
{
	m_Up = v;
	m_bViewMatrixDirty = true;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	LookAt
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void CCamera::LookAt(const vec3 &Point)
{
	m_Forward = Point - m_Position;
	m_Forward.Normalize();
	m_bViewMatrixDirty = true;

	vec3 Vector = vec3(m_Forward.x,0,m_Forward.z);

	// Horizontal angle
	if (Vector.z < 0)
		m_HAngle = -GetAngle(Vector, vec3(1,0,0));
	else
		m_HAngle = GetAngle(Vector, vec3(1,0,0));

	// Vertical angle
	if (m_Forward.y < 0)
		m_VAngle = -GetAngle(Vector, m_Forward);
	else
		m_VAngle = GetAngle(Vector, m_Forward);
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	SetForward
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void CCamera::SetForward(const vec3 &View)
{
	m_Forward = View;
	m_Forward.Normalize();
	m_bViewMatrixDirty = true;

	vec3 Vector = vec3(m_Forward.x,0,m_Forward.z);

	// Horizontal angle
	if (Vector.z < 0)
		m_HAngle = -GetAngle(Vector, vec3(1,0,0));
	else
		m_HAngle = GetAngle(Vector, vec3(1,0,0));

	// Vertical angle
	if (m_Forward.y < 0)
		m_VAngle = -GetAngle(Vector, m_Forward);
	else
		m_VAngle = GetAngle(Vector, m_Forward);
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	Move
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void CCamera::Move(const vec3 &Velocity)
{
	m_Position += Velocity;
	m_bViewMatrixDirty = true;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	Look
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void CCamera::Look(fp32 DeltaX, fp32 DeltaY)
{
	if (DeltaX == 0.0f && DeltaY == 0.0f)
		return;

	m_HAngle += DeltaX;
	m_VAngle -= DeltaY;
	m_VAngle = Clamp(m_VAngle, -FP32_PIHALF + 0.01f, FP32_PIHALF - 0.01f);

	if (m_HAngle > FP32_PI2)
		m_HAngle -= FP32_PI2;
	else if (m_VAngle < 0)
		m_HAngle += FP32_PI2;

	fp32 CosYaw		= FCos(m_HAngle);
	fp32 SinYaw		= FSin(m_HAngle);
	fp32 SinPitch	= FSin(m_VAngle);
	fp32 CosPitch	= FCos(m_VAngle);

	m_Forward.x = CosYaw * CosPitch;
	m_Forward.y = SinPitch;
	m_Forward.z = SinYaw * CosPitch;
	m_bViewMatrixDirty = true;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	UpdateMatrices
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void CCamera::UpdateMatrices()
{
	if (m_bViewMatrixDirty)
	{
		m_ViewMatrix.LoadLookAt(m_Position, m_Forward, m_Up);
		m_ViewMatrixInverse = m_ViewMatrix.GetOrthogonalInverse();

		m_bViewMatrixDirty = false;
	}
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	GetViewMatrix
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
const mat4& CCamera::GetViewMatrix()
{
	UpdateMatrices();
	return m_ViewMatrix;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	GetViewMatrixInverse
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
const mat4& CCamera::GetViewMatrixInverse()
{
	UpdateMatrices();
	return m_ViewMatrixInverse;
}
