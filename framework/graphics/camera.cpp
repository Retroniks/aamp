// ----------------------------------------------------------------
// File: camera.cpp
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#include <framework/base/libc.h>
#include <framework/math/math.h>
#include <framework/input/inputkit.h>
#include "graphics.h"
#include "camera.h"

using namespace NFramework;

// ----------------------------------------------------------------
// Name:		None
// Description: None
// ----------------------------------------------------------------
CCamera::CCamera()
{
	SetUpVector(vec3(0,1,0));
	SetViewVector(vec3(0,0,-1));

	SetFOV(90);
	SetNearClip(1);
	SetFarClip(1000);

	m_UseInfProjection = false;
}

// ----------------------------------------------------------------
// Name:		None
// Description: None
// ----------------------------------------------------------------
CCamera::~CCamera()
{
}

// ----------------------------------------------------------------
// Name:		ApplyTransform
// Description: None
// ----------------------------------------------------------------
void CCamera::ApplyTransform() const
{
	NGraphics::LookAt(m_Position, m_Position + m_View, m_Up);
}

// ----------------------------------------------------------------
// Name:		ApplyProjection
// Description: None
// ----------------------------------------------------------------
void CCamera::ApplyProjection() const
{
	if (m_UseInfProjection)
		NGraphics::QuickLoadInfPerspectiveProjection(m_FOV, m_NearClip);
	else
		NGraphics::QuickLoadPerspectiveProjection(m_FOV, m_NearClip, m_FarClip);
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
		m_HAngle = -GetAngle(Vector, vec3(1,0,0));
	else
		m_HAngle = GetAngle(Vector, vec3(1,0,0));

	// Vertical angle
	if (m_View.y < 0)
		m_VAngle = -GetAngle(Vector, m_View);
	else
		m_VAngle = GetAngle(Vector, m_View);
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
		m_HAngle = -GetAngle(Vector, vec3(1,0,0));
	else
		m_HAngle = GetAngle(Vector, vec3(1,0,0));

	// Vertical angle
	if (m_View.y < 0)
		m_VAngle = -GetAngle(Vector, m_View);
	else
		m_VAngle = GetAngle(Vector, m_View);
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
// Name:		Update
// Description: None
// ----------------------------------------------------------------
void CCamera::Update(NInputKit::CMouseController Mouse)
{
	int DeltaX = Mouse.GetMovementX();
	int DeltaY = Mouse.GetMovementY();

	if (DeltaX == 0 && DeltaY == 0)
		return;

	m_HAngle += 0.002f * DeltaX;
	m_VAngle -= 0.002f * DeltaY;
	m_VAngle = Clamp(m_VAngle, -PI / 2.0f + 0.01f, PI / 2.0f - 0.01f);

	if (m_HAngle > 2.0f * PI)
		m_HAngle -= 2.0f * PI;
	else if (m_VAngle < 0)
		m_HAngle += 2.0f * PI;

	fp32 CosYaw		= Cos(m_HAngle);
	fp32 SinYaw		= Sin(m_HAngle);
	fp32 SinPitch	= Sin(m_VAngle);
	fp32 CosPitch	= Cos(m_VAngle);

	m_View.x = CosYaw * CosPitch;
	m_View.y = SinPitch;
	m_View.z = SinYaw * CosPitch;
}

// ----------------------------------------------------------------
// Name:		ComputeFrustumCorners
// Description: None
// ----------------------------------------------------------------
void CCamera::ComputeFrustumPoints(vec3 pPoints[8], fp32 Near, fp32 Far, fp32 Aspect) const
{
	vec3 z = m_View;
	vec3 x = z.Cross(m_Up); x.Normalize();
	vec3 y = x.Cross(z);

	fp32 tanfov = Tan(DegToRad(m_FOV) * 0.5f);

	fp32 NearPlaneHeight = tanfov * Near;
	fp32 NearPlaneWidth = NearPlaneHeight * Aspect;

	fp32 FarPlaneHeight = tanfov * Far;
	fp32 FarPlaneWidth = FarPlaneHeight * Aspect;

	vec3 NearPlaneCenter = m_Position + z * Near;
	vec3 FarPlaneCenter = m_Position + z * Far;

	pPoints[0] = vec3(NearPlaneCenter - x*NearPlaneWidth - y*NearPlaneHeight);
	pPoints[1] = vec3(NearPlaneCenter - x*NearPlaneWidth + y*NearPlaneHeight);
	pPoints[2] = vec3(NearPlaneCenter + x*NearPlaneWidth + y*NearPlaneHeight);
	pPoints[3] = vec3(NearPlaneCenter + x*NearPlaneWidth - y*NearPlaneHeight);

	pPoints[4] = vec3(FarPlaneCenter - x*FarPlaneWidth - y*FarPlaneHeight);
	pPoints[5] = vec3(FarPlaneCenter - x*FarPlaneWidth + y*FarPlaneHeight);
	pPoints[6] = vec3(FarPlaneCenter + x*FarPlaneWidth + y*FarPlaneHeight);
	pPoints[7] = vec3(FarPlaneCenter + x*FarPlaneWidth - y*FarPlaneHeight);
}