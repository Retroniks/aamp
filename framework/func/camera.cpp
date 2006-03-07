// ----------------------------------------------------------------
// File: camera.cpp
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#include <foo/base/base.h>
#include <foo/base/math.h>
#include <framework/input/inputserver.h>
#include <framework/opengl/device.h>
#include <framework/math/math.h>
#include "camera.h"

using namespace NFramework;

// ----------------------------------------------------------------
// Name:		None
// Description: None
// ----------------------------------------------------------------
CCamera::CCamera()
{
	m_Up = vec3(0,1,0);
	SetViewVector(vec3(1,0,0));
}

// ----------------------------------------------------------------
// Name:		None
// Description: None
// ----------------------------------------------------------------
CCamera::~CCamera()
{
}

// ----------------------------------------------------------------
// Name:		Apply
// Description: None
// ----------------------------------------------------------------
void CCamera::Apply() const
{
	g_pGLDevice->LookAt(m_Position, m_Position + m_View, m_Up);
}

// ----------------------------------------------------------------
// Name:		SetPosition
// Description: None
// ----------------------------------------------------------------
void CCamera::SetPosition(const vec3 &Position)
{
	m_Position = Position;
}

// ----------------------------------------------------------------
// Name:		SetViewPoint
// Description: None
// ----------------------------------------------------------------
void CCamera::SetViewPoint(const vec3 &Point)
{
	m_View = Point - m_Position;
	m_View.Normalize();

	vec3 Vector = vec3(m_View.x,0,m_View.z);

	// Horizontal angle
	if (Vector.z < 0)
		m_HAngle = -NMath::GetAngle(Vector, vec3(1,0,0));
	else
		m_HAngle = NMath::GetAngle(Vector, vec3(1,0,0));

	// Vertical angle
	if (m_View.y < 0)
		m_VAngle = -NMath::GetAngle(Vector, m_View);
	else
		m_VAngle = NMath::GetAngle(Vector, m_View);
}

// ----------------------------------------------------------------
// Name:		SetViewVector
// Description: None
// ----------------------------------------------------------------
void CCamera::SetViewVector(const vec3 &View)
{
	m_View = View;
	m_View.Normalize();

	vec3 Vector = vec3(m_View.x,0,m_View.z);

	// Horizontal angle
	if (Vector.z < 0)
		m_HAngle = -NMath::GetAngle(Vector, vec3(1,0,0));
	else
		m_HAngle = NMath::GetAngle(Vector, vec3(1,0,0));

	// Vertical angle
	if (m_View.y < 0)
		m_VAngle = -NMath::GetAngle(Vector, m_View);
	else
		m_VAngle = NMath::GetAngle(Vector, m_View);
}

// ----------------------------------------------------------------
// Name:		Displace
// Description: None
// ----------------------------------------------------------------
void CCamera::Displace(const vec3 &Velocity)
{
	m_Position += Velocity;
}

// ----------------------------------------------------------------
// Name:		SetViewByMouse
// Description: None
// ----------------------------------------------------------------
void CCamera::SetViewByMouse(float MouseSens)
{
	static int16 DeltaX, DeltaY;

	DeltaX = IInputServer::GetInstance().GetMouse().GetMovementX();
	DeltaY = IInputServer::GetInstance().GetMouse().GetMovementY();

	if (DeltaX == 0 && DeltaY == 0)
		return;

	m_HAngle += DeltaX * MouseSens;
	m_VAngle -= DeltaY * MouseSens;

	if (m_VAngle > PI / 2.0f - 0.01f)
		m_VAngle = PI / 2.0f - 0.01f;
	else if (m_VAngle < -PI / 2.0f + 0.01f)
		m_VAngle = -PI / 2.0f + 0.01f;

	if (m_HAngle > 2.0f * PI)
		m_HAngle -= 2.0f * PI;
	else if (m_VAngle < 0)
		m_HAngle += 2.0f * PI;

	fp32 CosYaw		= NFoo::cos(m_HAngle);
	fp32 SinYaw		= NFoo::sin(m_HAngle);
	fp32 SinPitch	= NFoo::sin(m_VAngle);
	fp32 CosPitch	= NFoo::cos(m_VAngle);

	m_View.x = CosYaw * CosPitch;
	m_View.y = SinPitch;
	m_View.z = SinYaw * CosPitch;
}
