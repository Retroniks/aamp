// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// File: camera.cpp
//
// Copyright (C) Markus Buretorp
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

#include <framework/base/libc.h>
#include <framework/math/math.h>
#include <framework/input/inputkit.h>
#include "graphicsdevice.h"
#include "camera.h"

using namespace NFramework;

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	None
// Description: None
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
CCamera::CCamera()
{
	m_Up = vec3(0, 1, 0);
	m_View = vec3(0, 0, -1);

	SetProjectionParams(DegToRad(90.0f), 4.0f/3.0f, 1.0f, 1000.0f);
	UpdateViewMatrix();
	UpdateProjectionMatrix();
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	None
// Description: None
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
CCamera::~CCamera()
{
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	ApplyTransform
// Description: None
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void CCamera::ApplyTransform() const
{
	NGraphicsKit::LoadModelViewMatrix(m_ViewMatrix);
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	ApplyProjection
// Description: None
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void CCamera::ApplyProjection() const
{
	NGraphicsKit::LoadProjectionMatrix(m_ProjectionMatrix);
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	SetPosition
// Description: None
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void CCamera::SetPosition(const vec3 &Position)
{
	m_Position = Position;

	UpdateViewMatrix();
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	SetUpVector
// Description: None
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void NFramework::CCamera::SetUpVector(const vec3 &v)
{
	m_Up = v;

	UpdateViewMatrix();
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	SetProjectionProperties
// Description: None
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void NFramework::CCamera::SetProjectionParams(fp32 Fov, fp32 Aspect, fp32 Near, fp32 Far)
{
	m_Fov = Fov;
	m_AspectRatio = Aspect;
	m_FarClip = Far;
	m_NearClip = Near;

	UpdateProjectionMatrix();
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	LookAt
// Description: None
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void CCamera::LookAt(const vec3 &Point)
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

	UpdateViewMatrix();
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	LookAlong
// Description: None
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void CCamera::LookAlong(const vec3 &View)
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

	UpdateViewMatrix();
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	Displace
// Description: None
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void CCamera::Displace(const vec3 &Velocity)
{
	m_Position += Velocity;

	UpdateViewMatrix();
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	Update
// Description: None
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void CCamera::Update(const NInputKit::CMouseController &Mouse)
{
	int DeltaX = Mouse.GetMovement().x;
	int DeltaY = Mouse.GetMovement().y;

	if (DeltaX == 0 && DeltaY == 0)
		return;

	m_HAngle += 0.005f * DeltaX;
	m_VAngle -= 0.005f * DeltaY;
	m_VAngle = Clamp(m_VAngle, -FP32_PIHALF + 0.01f, FP32_PIHALF - 0.01f);

	if (m_HAngle > FP32_PI2)
		m_HAngle -= FP32_PI2;
	else if (m_VAngle < 0)
		m_HAngle += FP32_PI2;

	fp32 CosYaw		= Cos(m_HAngle);
	fp32 SinYaw		= Sin(m_HAngle);
	fp32 SinPitch	= Sin(m_VAngle);
	fp32 CosPitch	= Cos(m_VAngle);

	m_View.x = CosYaw * CosPitch;
	m_View.y = SinPitch;
	m_View.z = SinYaw * CosPitch;

	UpdateViewMatrix();
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	GetFrustumPoints
// Description: None
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void CCamera::GetFrustumPoints(vec3 pPoints[8], fp32 Near, fp32 Far, fp32 Aspect) const
{
	vec3 z = m_View;
	vec3 x = Cross(z, m_Up); x.Normalize();
	vec3 y = Cross(x, z);

	fp32 tanfov = Tan(m_Fov * 0.5f);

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

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	UpdateViewMatrix
// Description: None
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void NFramework::CCamera::UpdateViewMatrix()
{
	m_ViewMatrix.LookAt(m_Position, m_View, m_Up);
	m_ViewMatrixInverse = m_ViewMatrix.GetOrthogonalInverse();
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	UpdateProjectionMatrix
// Description: None
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void NFramework::CCamera::UpdateProjectionMatrix()
{
	m_ProjectionMatrix.LoadPerspectiveProjection(m_Fov, m_AspectRatio, m_NearClip, m_FarClip);
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	UpdateFrustum
// Description: None
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void NFramework::CCamera::UpdateFrustum()
{
	m_Frustum.Extract(m_ProjectionMatrix * m_ViewMatrix);
}
