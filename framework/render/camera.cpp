// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// File: camera.cpp
//
// Copyright (C) Markus Buretorp
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

#include <framework/base/libc.h>
#include <framework/math/math.h>
#include "camera.h"

using namespace NFramework;

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	CCamera
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
CCamera::CCamera() : m_bViewMatrixDirty(true), m_bProjectionMatrixDirty(true)
{
	SetUpVector(vec3(0, 1, 0));
	SetForwardVector(vec3(0, 0, -1));
	SetProjection(DegToRad(75.0f), 16.0f/9.0f, 1.0f, 1000.0f);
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
// Function:	SetUpVector
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void NFramework::CCamera::SetUpVector(const vec3 &v)
{
	m_Up = v;
	m_bViewMatrixDirty = true;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	SetProjectionProperties
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void NFramework::CCamera::SetProjection(fp32 Fov, fp32 Aspect, fp32 Near, fp32 Far)
{
	m_FieldOfView = Fov;
	m_AspectRatio = Aspect;
	m_FarClip = Far;
	m_NearClip = Near;
	m_bProjectionMatrixDirty = true;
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
// Function:	SetForwardVector
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void CCamera::SetForwardVector(const vec3 &View)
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
// Function:	Displace
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void CCamera::Displace(const vec3 &Velocity)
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
// Function:	GetClipVolumePoints
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void CCamera::GetClipVolumePoints(vec3 pPoints[8], fp32 Near, fp32 Far, fp32 Aspect) const
{
	vec3 z = m_Forward;
	vec3 x = Cross(z, m_Up); x.Normalize();
	vec3 y = Cross(x, z);

	fp32 TanFovHalf = FTan(m_FieldOfView * 0.5f);

	fp32 NearPlaneHeight = TanFovHalf * Near;
	fp32 NearPlaneWidth = NearPlaneHeight * Aspect;

	fp32 FarPlaneHeight = TanFovHalf * Far;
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

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	UpdateMatrices
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void NFramework::CCamera::UpdateMatrices()
{
	if (m_bViewMatrixDirty)
	{
		m_ViewMatrix.LoadLookAt(m_Position, m_Forward, m_Up);
		m_ViewMatrixInverse = m_ViewMatrix.GetOrthogonalInverse();
	}

	if (m_bProjectionMatrixDirty)
	{
		m_ProjectionMatrix.LoadPerspectiveProjection(m_FieldOfView, m_AspectRatio, m_NearClip, m_FarClip);
		m_ProjectionMatrixInverse = m_ProjectionMatrix.GetInverse();
	}

	if (m_bViewMatrixDirty || m_bProjectionMatrixDirty)
	{
		m_ViewProjectionMatrix = m_ProjectionMatrix * m_ViewMatrix;
		m_ClipVolume.Extract(m_ViewProjectionMatrix, m_Position);

		m_bViewMatrixDirty = false;
		m_bProjectionMatrixDirty = true;
	}
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	GetViewMatrix
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
const mat4& NFramework::CCamera::GetViewMatrix()
{
	UpdateMatrices();
	return m_ViewMatrix;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	GetViewMatrixInverse
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
const mat4& NFramework::CCamera::GetViewMatrixInverse()
{
	UpdateMatrices();
	return m_ViewMatrixInverse;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	GetViewProjectionMatrix
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
const mat4& NFramework::CCamera::GetViewProjectionMatrix()
{
	UpdateMatrices();
	return m_ViewProjectionMatrix;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	GetProjectionMatrix
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
const mat4& NFramework::CCamera::GetProjectionMatrix()
{
	UpdateMatrices();
	return m_ProjectionMatrix;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	GetProjectionMatrixInverse
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
const mat4& NFramework::CCamera::GetProjectionMatrixInverse()
{
	UpdateMatrices();
	return m_ProjectionMatrixInverse;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	GetClipVolume
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
const CClipVolume& NFramework::CCamera::GetClipVolume()
{
	UpdateMatrices();
	return m_ClipVolume;
}
