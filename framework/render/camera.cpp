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
CCamera::CCamera()
{
	m_Up = vec3(0, 1, 0);
	m_Forward = vec3(0, 0, -1);

	SetProjection(DegToRad(90.0f), 4.0f/3.0f, 1.0f, 1000.0f);
	UpdateViewMatrix();
	UpdateProjectionMatrix();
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

	UpdateViewMatrix();
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	SetUpVector
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void NFramework::CCamera::SetUpVector(const vec3 &v)
{
	m_Up = v;

	UpdateViewMatrix();
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	SetProjectionProperties
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void NFramework::CCamera::SetProjection(fp32 Fov, fp32 Aspect, fp32 Near, fp32 Far)
{
	m_Fov = Fov;
	m_AspectRatio = Aspect;
	m_FarClip = Far;
	m_NearClip = Near;

	UpdateProjectionMatrix();
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	LookAt
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void CCamera::LookAt(const vec3 &Point)
{
	m_Forward = Point - m_Position;
	m_Forward.Normalize();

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

	UpdateViewMatrix();
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	LookAlong
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void CCamera::LookAlong(const vec3 &View)
{
	m_Forward = View;
	m_Forward.Normalize();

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

	UpdateViewMatrix();
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	Displace
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void CCamera::Displace(const vec3 &Velocity)
{
	m_Position += Velocity;

	UpdateViewMatrix();
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	Update
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void CCamera::Update(fp32 DeltaX, fp32 DeltaY)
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

	fp32 CosYaw		= Cos(m_HAngle);
	fp32 SinYaw		= Sin(m_HAngle);
	fp32 SinPitch	= Sin(m_VAngle);
	fp32 CosPitch	= Cos(m_VAngle);

	m_Forward.x = CosYaw * CosPitch;
	m_Forward.y = SinPitch;
	m_Forward.z = SinYaw * CosPitch;

	UpdateViewMatrix();
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	GetFrustumPoints
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void CCamera::GetFrustumPoints(vec3 pPoints[8], fp32 Near, fp32 Far, fp32 Aspect) const
{
	vec3 z = m_Forward;
	vec3 x = Cross(z, m_Up); x.Normalize();
	vec3 y = Cross(x, z);

	fp32 TanFovHalf = Tan(m_Fov * 0.5f);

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
// Function:	UpdateViewMatrix
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void NFramework::CCamera::UpdateViewMatrix()
{
	m_ViewMatrix.LoadLookAt(m_Position, m_Forward, m_Up);
	m_ViewMatrixInverse = m_ViewMatrix.GetOrthogonalInverse();
	m_ViewProjectionMatrix = m_ProjectionMatrix * m_ViewMatrix;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	UpdateProjectionMatrix
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void NFramework::CCamera::UpdateProjectionMatrix()
{
	m_ProjectionMatrix.LoadPerspectiveProjection(m_Fov, m_AspectRatio, m_NearClip, m_FarClip);
	m_ProjectionMatrixInverse = m_ProjectionMatrix.GetInverse();
	m_ViewProjectionMatrix = m_ProjectionMatrix * m_ViewMatrix;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	UpdateFrustum
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void NFramework::CCamera::UpdateFrustum()
{
	m_Frustum.Extract(m_ProjectionMatrix * m_ViewMatrix, m_Position);
}
