// ----------------------------------------------------------------
// File: camera.cpp
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#include <foo/base/base.h>
#include <foo/base/math.h>
#include <framework/math/math.h>
#include <framework/opengl/opengl.h>
#include <framework/input/inputkit.h>
#include "camera.h"

using namespace NFramework;

// ----------------------------------------------------------------
// Name:		None
// Description: None
// ----------------------------------------------------------------
CCamera::CCamera()
{
	SetUp(vec3(0,1,0));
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
	NOpenGL::LookAt(m_Position, m_Position + m_View, m_Up);
}

// ----------------------------------------------------------------
// Name:		ApplyProjection
// Description: None
// ----------------------------------------------------------------
void CCamera::ApplyProjection() const
{
	if (m_UseInfProjection)
		NOpenGL::QuickLoadInfPerspectiveProjection(m_FOV, m_NearClip);
	else
		NOpenGL::QuickLoadPerspectiveProjection(m_FOV, m_NearClip, m_FarClip);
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

	DeltaX = CInputKit::GetInstance().GetMouse().GetMovementX();
	DeltaY = CInputKit::GetInstance().GetMouse().GetMovementY();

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

// ----------------------------------------------------------------
// Name:		ComputeFrustumCorners
// Description: None
// ----------------------------------------------------------------
void CCamera::ComputeFrustumPoints(vec3 pPoints[8], fp32 Near, fp32 Far, fp32 Aspect, fp32 Scale) const
{
	vec3 z = m_View;
	vec3 x = z.Cross(m_Up); x.Normalize();
	vec3 y = x.Cross(z);

	fp32 tanfov = NFoo::tan(NMath::DegToRad(m_FOV) * 0.5f);

	fp32 NearPlaneHeight = tanfov * Near;
	fp32 NearPlaneWidth = NearPlaneHeight * Aspect;

	fp32 FarPlaneHeight = tanfov * Far;
	fp32 FarPlaneWidth = FarPlaneHeight * Aspect;

	vec3 vNearPlaneCenter = m_Position + z * Near;
	vec3 vFarPlaneCenter = m_Position + z * Far;

	pPoints[0] = vec3(vNearPlaneCenter - x*NearPlaneWidth - y*NearPlaneHeight);
	pPoints[1] = vec3(vNearPlaneCenter - x*NearPlaneWidth + y*NearPlaneHeight);
	pPoints[2] = vec3(vNearPlaneCenter + x*NearPlaneWidth + y*NearPlaneHeight);
	pPoints[3] = vec3(vNearPlaneCenter + x*NearPlaneWidth - y*NearPlaneHeight);

	pPoints[4] = vec3(vFarPlaneCenter - x*FarPlaneWidth - y*FarPlaneHeight);
	pPoints[5] = vec3(vFarPlaneCenter - x*FarPlaneWidth + y*FarPlaneHeight);
	pPoints[6] = vec3(vFarPlaneCenter + x*FarPlaneWidth + y*FarPlaneHeight);
	pPoints[7] = vec3(vFarPlaneCenter + x*FarPlaneWidth - y*FarPlaneHeight);

	/*
	vec3 Center(0.0f, 0.0f, 0.0f);
	for (int i = 0; i < 8; i++) 
		Center += pPoints[i];

	Center /= 8.0f;

	for (int i = 0; i < 8; i++) 
		pPoints[i] += (pPoints[i] - Center) * (Scale - 1.0f);
	*/
}